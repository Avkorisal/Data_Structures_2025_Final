#include "Bank.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <iostream>

using Clock = std::chrono::system_clock;

static std::string timeToString(std::chrono::system_clock::time_point t) {
    time_t tt = Clock::to_time_t(t);
    return std::to_string(static_cast<long long>(tt));
}

static std::string formatTime(std::chrono::system_clock::time_point t) {
    std::time_t tt = Clock::to_time_t(t);
    std::tm tm;
#if defined(_WIN32)
    localtime_s(&tm, &tt);
#else
    localtime_r(&tt, &tm);
#endif
    std::ostringstream ss;
    ss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

static const char* txTypeToString(TxType t) {
    switch (t) {
        case TxType::CREATE: return "CREATE";
        case TxType::DEPOSIT: return "DEPOSIT";
        case TxType::WITHDRAW: return "WITHDRAW";
        case TxType::TRANSFER_IN: return "TRANSFER_IN";
        case TxType::TRANSFER_OUT: return "TRANSFER_OUT";
        case TxType::UPDATE: return "UPDATE";
        case TxType::DELETE: return "DELETE";
        default: return "UNKNOWN";
    }
}

Bank::Bank() { load(); }
Bank::~Bank() { save(); }

std::optional<Account*> Bank::findAccountPtr(int id) {
    for (auto& a : accounts) if (a.id == id) return &a;
    return std::nullopt;
}

int Bank::createAccount(const std::string& owner, double initialDeposit) {
    auto now = Clock::now();
    Account acc(nextId++, owner, initialDeposit, now);
    accounts.push_back(acc);
    return acc.id;
}

bool Bank::updateAccountOwner(int id, const std::string& newOwner) {
    auto a = findAccountPtr(id);
    if (!a) return false;
    (*a)->owner = newOwner;
    (*a)->addTx({ TxType::UPDATE, 0, Clock::now(), "Owner updated" });
    return true;
}

bool Bank::removeAccount(int id) {
    for (auto it = accounts.begin(); it != accounts.end(); ++it) {
        if (it->id == id) {
            accounts.erase(it);
            return true;
        }
    }
    return false;
}

std::optional<double> Bank::getBalance(int id) {
    auto a = findAccountPtr(id);
    if (!a) return std::nullopt;
    return (*a)->balance;
}

bool Bank::deposit(int id, double amount) {
    if (amount <= 0) return false;
    auto a = findAccountPtr(id);
    if (!a) return false;
    double oldBalance = (*a)->balance;
    (*a)->balance += amount;
    (*a)->addTx({ TxType::DEPOSIT, amount, Clock::now(), "Deposit" });
    recordOperation(id, oldBalance, (*a)->balance, "Deposit");
    return true;
}

bool Bank::withdraw(int id, double amount) {
    if (amount <= 0) return false;
    auto a = findAccountPtr(id);
    if (!a) return false;
    if ((*a)->balance < amount) return false;
    double oldBalance = (*a)->balance;
    (*a)->balance -= amount;
    (*a)->addTx({ TxType::WITHDRAW, amount, Clock::now(), "Withdraw" });
    recordOperation(id, oldBalance, (*a)->balance, "Withdraw");
    return true;
}

bool Bank::transfer(int fromId, int toId, double amount) {
    if (amount <= 0) return false;
    if (fromId == toId) return false;
    auto fa = findAccountPtr(fromId);
    auto ta = findAccountPtr(toId);
    if (!fa || !ta) return false;
    if ((*fa)->balance < amount) return false;
    
    double fromOldBalance = (*fa)->balance;
    double toOldBalance = (*ta)->balance;
    
    (*fa)->balance -= amount;
    (*ta)->balance += amount;
    auto now = Clock::now();
    (*fa)->addTx({ TxType::TRANSFER_OUT, amount, now, "Transfer to " + std::to_string(toId) });
    (*ta)->addTx({ TxType::TRANSFER_IN, amount, now, "Transfer from " + std::to_string(fromId) });
    
    recordOperation(fromId, fromOldBalance, (*fa)->balance, "Transfer Out");
    recordOperation(toId, toOldBalance, (*ta)->balance, "Transfer In");
    return true;
}

// ============ QUEUE OPERATIONS ============
void Bank::queueTransaction(int fromId, double amount, const std::string& type, int toId) {
    PendingTransaction pt;
    pt.fromId = fromId;
    pt.amount = amount;
    pt.type = type;
    pt.toId = toId;
    pt.timestamp = Clock::now();
    pendingTransactions.enqueue(pt);
}

bool Bank::processPendingTransaction() {
    if (pendingTransactions.isEmpty()) return false;
    
    PendingTransaction pt = pendingTransactions.dequeue();
    
    if (pt.type == "DEPOSIT") {
        return deposit(pt.fromId, pt.amount);
    } else if (pt.type == "WITHDRAW") {
        return withdraw(pt.fromId, pt.amount);
    } else if (pt.type == "TRANSFER") {
        return transfer(pt.fromId, pt.toId, pt.amount);
    }
    return false;
}

void Bank::listPendingTransactions() const {
    std::cout << "\n========== PENDING TRANSACTIONS ==========\n";
    if (pendingTransactions.isEmpty()) {
        std::cout << "No pending transactions.\n";
        return;
    }
    std::cout << "Account ID | Amount | Type | Timestamp\n";
    Queue<PendingTransaction> tempQueue = pendingTransactions;
    while (!tempQueue.isEmpty()) {
        PendingTransaction pt = tempQueue.dequeue();
        std::cout << pt.fromId << " | " << pt.amount << " | " << pt.type 
                  << " | " << formatTime(pt.timestamp) << '\n';
    }
}

int Bank::getPendingTransactionCount() const {
    return pendingTransactions.size();
}

// ============ WITHDRAWAL QUEUE OPERATIONS ============
void Bank::requestWithdrawal(int accountId, double amount) {
    PendingTransaction wr;
    wr.fromId = accountId;
    wr.amount = amount;
    wr.type = "WITHDRAW";
    wr.timestamp = Clock::now();
    withdrawalRequests.enqueue(wr);
}

bool Bank::processWithdrawalRequest() {
    if (withdrawalRequests.isEmpty()) return false;
    
    PendingTransaction wr = withdrawalRequests.dequeue();
    return withdraw(wr.fromId, wr.amount);
}

void Bank::listWithdrawalRequests() const {
    std::cout << "\n========== WITHDRAWAL REQUESTS ==========\n";
    if (withdrawalRequests.isEmpty()) {
        std::cout << "No pending withdrawal requests.\n";
        return;
    }
    std::cout << "Account ID | Amount | Timestamp\n";
    Queue<PendingTransaction> tempQueue = withdrawalRequests;
    while (!tempQueue.isEmpty()) {
        PendingTransaction wr = tempQueue.dequeue();
        std::cout << wr.fromId << " | " << wr.amount << " | " << formatTime(wr.timestamp) << '\n';
    }
}

// ============ UNDO/REDO STACK OPERATIONS ============
void Bank::recordOperation(int accountId, double oldBalance, double newBalance, const std::string& op) {
    UndoRedoOp operation;
    operation.accountId = accountId;
    operation.oldBalance = oldBalance;
    operation.newBalance = newBalance;
    operation.operation = op;
    operation.timestamp = Clock::now();
    undoStack.push(operation);
    redoStack.clear();
}

bool Bank::undo() {
    if (undoStack.isEmpty()) return false;
    
    UndoRedoOp op = undoStack.pop();
    auto a = findAccountPtr(op.accountId);
    if (!a) return false;
    
    (*a)->balance = op.oldBalance;
    redoStack.push(op);
    std::cout << "[✓] Undo: " << op.operation << " (Account " << op.accountId << ")\n";
    return true;
}

bool Bank::redo() {
    if (redoStack.isEmpty()) return false;
    
    UndoRedoOp op = redoStack.pop();
    auto a = findAccountPtr(op.accountId);
    if (!a) return false;
    
    (*a)->balance = op.newBalance;
    undoStack.push(op);
    std::cout << "[✓] Redo: " << op.operation << " (Account " << op.accountId << ")\n";
    return true;
}

bool Bank::hasUndoAvailable() const {
    return !undoStack.isEmpty();
}

bool Bank::hasRedoAvailable() const {
    return !redoStack.isEmpty();
}

// ============ DISPLAY OPERATIONS ============
void Bank::listAccounts() const {
    std::cout << "\n========== ALL ACCOUNTS ==========\n";
    std::cout << "ID | Owner | Balance | Created\n";
    for (const auto& a : accounts) {
        std::cout << a.id << " | " << a.owner << " | " << a.balance << " | " << formatTime(a.created_at) << '\n';
    }
}

void Bank::listAccountsSortedByBalance(bool ascending) const {
    std::vector<std::reference_wrapper<const Account>> refs;
    refs.reserve(accounts.size());
    for (const auto& a : accounts) refs.push_back(std::cref(a));
    std::sort(refs.begin(), refs.end(), [&](auto const& lhs, auto const& rhs) {
        if (ascending) return lhs.get().balance < rhs.get().balance;
        return lhs.get().balance > rhs.get().balance;
    });
    std::cout << "\n========== ACCOUNTS BY BALANCE ==========\n";
    std::cout << "ID | Owner | Balance | Created\n";
    for (const auto& r : refs) {
        const auto& a = r.get();
        std::cout << a.id << " | " << a.owner << " | " << a.balance << " | " << formatTime(a.created_at) << '\n';
    }
}

void Bank::listAccountsSortedByDate(bool oldestFirst) const {
    std::vector<std::reference_wrapper<const Account>> refs;
    refs.reserve(accounts.size());
    for (const auto& a : accounts) refs.push_back(std::cref(a));
    std::sort(refs.begin(), refs.end(), [&](auto const& lhs, auto const& rhs) {
        if (oldestFirst) return lhs.get().created_at < rhs.get().created_at;
        return lhs.get().created_at > rhs.get().created_at;
    });
    std::cout << "\n========== ACCOUNTS BY DATE ==========\n";
    std::cout << "ID | Owner | Balance | Created\n";
    for (const auto& r : refs) {
        const auto& a = r.get();
        std::cout << a.id << " | " << a.owner << " | " << a.balance << " | " << formatTime(a.created_at) << '\n';
    }
}

bool Bank::showAccountHistory(int id) const {
    for (const auto& a : accounts) {
        if (a.id == id) {
            std::cout << "\n========== ACCOUNT HISTORY ==========\n";
            std::cout << "Account " << a.id << " (" << a.owner << ")\n";
            std::cout << "Type | Amount | Time | Note\n";
            for (const auto& tx : a.history) {
                std::cout << txTypeToString(tx.type) << " | "
                          << tx.amount << " | "
                          << formatTime(tx.timestamp) << " | "
                          << tx.note << '\n';
            }
            return true;
        }
    }
    return false;
}

void Bank::save() {
    std::ofstream out("bank.dat");
    for (const auto& a : accounts) {
        out << a.id << '|' << a.owner << '|' << a.balance << '|' << timeToString(a.created_at) << '\n';
    }
}

void Bank::load() {
    std::ifstream in("bank.dat");
    if (!in) return;
    std::string line;
    while (std::getline(in, line)) {
        std::istringstream iss(line);
        Account acc;
        std::string token;

        if (!std::getline(iss, token, '|')) continue;
        acc.id = std::stoi(token);

        if (!std::getline(iss, acc.owner, '|')) acc.owner.clear();

        if (!std::getline(iss, token, '|')) token = "0";
        acc.balance = std::stod(token);

        if (!std::getline(iss, token)) token = "0";
        acc.created_at = Clock::from_time_t(static_cast<time_t>(std::stoll(token)));

        accounts.push_back(acc);
        if (acc.id >= nextId) nextId = acc.id + 1;
    }
}