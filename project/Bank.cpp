#include "Bank.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <iostream>

using Clock = std::chrono::system_clock;

// ============ HELPER FUNCTIONS ============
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
    case TxType::CREATE:		return "CREATE";
    case TxType::DEPOSIT:		return "DEPOSIT";
    case TxType::WITHDRAW:		return "WITHDRAW";
    case TxType::TRANSFER_IN:	return "TRANSFER_IN";
    case TxType::TRANSFER_OUT:	return "TRANSFER_OUT";
    case TxType::UPDATE:		return "UPDATE";
    case TxType::DELETE:		return "DELETE";
    default:					return "UNKNOWN";
    }
}

// ============ CONSTRUCTORS & DESTRUCTORS ============
Bank::Bank() { load(); }
Bank::~Bank() { save(); }

// ============ ACCOUNT OPERATIONS ============
std::optional<Account*> Bank::findAccountPtr(int id) {
    auto it = accountsMap.find(id);  // O(1) average
    if (it == accountsMap.end()) return std::nullopt;
    return &it->second;
}

int Bank::createAccount(const std::string& owner, double initialDeposit) {
    int id = nextId++;
    auto now = Clock::now();
    accountsMap.emplace(id, Account(id, owner, initialDeposit, now));
    creationOrder.push_back(id);
    return id;
}

bool Bank::removeAccount(int id) {
    if (accountsMap.erase(id) == 0) return false;  // O(1) average
    creationOrder.erase(std::find(creationOrder.begin(), creationOrder.end(), id));
    return true;
}

void Bank::listAccounts() const {
    std::cout << "\n========================================\n";
    std::cout << "ALL ACCOUNTS (" << accountsMap.size() << ")\n";
    std::cout << "========================================\n";
    
    std::cout << "\n" << std::left << std::setw(8) << "ID"
              << std::setw(20) << "Owner"
              << std::setw(12) << "Balance"
              << "Created\n";
    std::cout << std::string(75, '-') << "\n";
    
    for (int id : creationOrder) {  // Iterate in creation order
        const auto& a = accountsMap.at(id);
        std::cout << std::left << std::setw(8) << a.id
                  << std::setw(20) << a.owner
                  << std::setw(12) << std::fixed << std::setprecision(2) << a.balance
                  << formatTime(a.created_at) << "\n";
    }
    std::cout << "\n";
}

// ============ TRANSACTION OPERATIONS ============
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
    (*fa)->addTx({ TxType::TRANSFER_OUT, amount, now, 
        "Transfer to " + std::to_string(toId) });
    (*ta)->addTx({ TxType::TRANSFER_IN, amount, now, 
        "Transfer from " + std::to_string(fromId) });
    
    recordOperation(fromId, fromOldBalance, (*fa)->balance, "Transfer Out");
    recordOperation(toId, toOldBalance, (*ta)->balance, "Transfer In");
    return true;
}

// ============ QUEUE OPERATIONS - PENDING TRANSACTIONS ============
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
    std::cout << "\n========================================\n";
    std::cout << "PENDING TRANSACTIONS (" << pendingTransactions.size() << ")\n";
    std::cout << "========================================\n";
    
    if (pendingTransactions.isEmpty()) {
        std::cout << "\nNo pending transactions.\n";
        return;
    }
    
    std::cout << "\n" << std::left << std::setw(12) << "Account ID"
              << std::setw(12) << "Amount"
              << std::setw(12) << "Type"
              << "Time\n";
    std::cout << std::string(60, '-') << "\n";
    
    Queue<PendingTransaction> tempQueue = pendingTransactions;
    while (!tempQueue.isEmpty()) {
        PendingTransaction pt = tempQueue.dequeue();
        std::cout << std::left << std::setw(12) << pt.fromId
                  << std::setw(12) << std::fixed << std::setprecision(2) << pt.amount
                  << std::setw(12) << pt.type
                  << formatTime(pt.timestamp) << "\n";
    }
    std::cout << "\n";
}

int Bank::getPendingTransactionCount() const {
    return pendingTransactions.size();
}

// ============ QUEUE OPERATIONS - WITHDRAWAL REQUESTS ============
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
    std::cout << "\n========================================\n";
    std::cout << "WITHDRAWAL REQUESTS (" << withdrawalRequests.size() << ")\n";
    std::cout << "========================================\n";
    
    if (withdrawalRequests.isEmpty()) {
        std::cout << "\nNo pending withdrawal requests.\n";
        return;
    }
    
    std::cout << "\n" << std::left << std::setw(12) << "Account ID"
              << std::setw(12) << "Amount"
              << "Time\n";
    std::cout << std::string(50, '-') << "\n";
    
    Queue<PendingTransaction> tempQueue = withdrawalRequests;
    while (!tempQueue.isEmpty()) {
        PendingTransaction wr = tempQueue.dequeue();
        std::cout << std::left << std::setw(12) << wr.fromId
                  << std::setw(12) << std::fixed << std::setprecision(2) << wr.amount
                  << formatTime(wr.timestamp) << "\n";
    }
    std::cout << "\n";
}

// ============ STACK OPERATIONS - UNDO/REDO ============
void Bank::recordOperation(int accountId, double oldBalance, double newBalance, 
    const std::string& op) {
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
    return true;
}

bool Bank::redo() {
    if (redoStack.isEmpty()) return false;
    
    UndoRedoOp op = redoStack.pop();
    auto a = findAccountPtr(op.accountId);
    if (!a) return false;
    
    (*a)->balance = op.newBalance;
    undoStack.push(op);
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
    std::cout << "\n========================================\n";
    std::cout << "ALL ACCOUNTS (" << accountsMap.size() << ")\n";
    std::cout << "========================================\n";
    
    std::cout << "\n" << std::left << std::setw(8) << "ID"
              << std::setw(20) << "Owner"
              << std::setw(12) << "Balance"
              << "Created\n";
    std::cout << std::string(75, '-') << "\n";
    
    for (int id : creationOrder) {  // Iterate in creation order
        const auto& a = accountsMap.at(id);
        std::cout << std::left << std::setw(8) << a.id
                  << std::setw(20) << a.owner
                  << std::setw(12) << std::fixed << std::setprecision(2) << a.balance
                  << formatTime(a.created_at) << "\n";
    }
    std::cout << "\n";
}

void Bank::listAccountsSortedByBalance(bool ascending) const {
    std::vector<std::reference_wrapper<const Account>> refs;
    refs.reserve(accounts.size());
    for (const auto& a : accounts) refs.push_back(std::cref(a));
    
    std::sort(refs.begin(), refs.end(), [&](auto const& lhs, auto const& rhs) {
        if (ascending) return lhs.get().balance < rhs.get().balance;
        return lhs.get().balance > rhs.get().balance;
    });
    
    std::string title = ascending ? "LOW to HIGH" : "HIGH to LOW";
    std::cout << "\n========================================\n";
    std::cout << "ACCOUNTS BY BALANCE (" << title << ")\n";
    std::cout << "========================================\n";
    
    std::cout << "\n" << std::left << std::setw(8) << "ID"
              << std::setw(20) << "Owner"
              << std::setw(12) << "Balance"
              << "Created\n";
    std::cout << std::string(75, '-') << "\n";
    
    for (const auto& r : refs) {
        const auto& a = r.get();
        std::cout << std::left << std::setw(8) << a.id
                  << std::setw(20) << a.owner
                  << std::setw(12) << std::fixed << std::setprecision(2) << a.balance
                  << formatTime(a.created_at) << "\n";
    }
    std::cout << "\n";
}

void Bank::listAccountsSortedByDate(bool oldestFirst) const {
    std::vector<std::reference_wrapper<const Account>> refs;
    refs.reserve(accounts.size());
    for (const auto& a : accounts) refs.push_back(std::cref(a));
    
    std::sort(refs.begin(), refs.end(), [&](auto const& lhs, auto const& rhs) {
        if (oldestFirst) return lhs.get().created_at < rhs.get().created_at;
        return lhs.get().created_at > rhs.get().created_at;
    });
    
    std::string title = oldestFirst ? "OLDEST FIRST" : "NEWEST FIRST";
    std::cout << "\n========================================\n";
    std::cout << "ACCOUNTS BY DATE (" << title << ")\n";
    std::cout << "========================================\n";
    
    std::cout << "\n" << std::left << std::setw(8) << "ID"
              << std::setw(20) << "Owner"
              << std::setw(12) << "Balance"
              << "Created\n";
    std::cout << std::string(75, '-') << "\n";
    
    for (const auto& r : refs) {
        const auto& a = r.get();
        std::cout << std::left << std::setw(8) << a.id
                  << std::setw(20) << a.owner
                  << std::setw(12) << std::fixed << std::setprecision(2) << a.balance
                  << formatTime(a.created_at) << "\n";
    }
    std::cout << "\n";
}

bool Bank::showAccountHistory(int id) const {
    for (const auto& a : accounts) {
        if (a.id == id) {
            std::cout << "\n========================================\n";
            std::cout << "ACCOUNT HISTORY (ID: " << a.id << ")\n";
            std::cout << "========================================\n";
            std::cout << "\nAccount: " << a.id << "  |  Owner: " << a.owner << "\n";
            std::cout << std::string(75, '-') << "\n";
            
            std::cout << std::left << std::setw(15) << "Type"
                      << std::setw(12) << "Amount"
                      << std::setw(20) << "Timestamp"
                      << "Note\n";
            std::cout << std::string(75, '-') << "\n";
            
            for (const auto& tx : a.history) {
                std::cout << std::left << std::setw(15) << txTypeToString(tx.type)
                          << std::setw(12) << std::fixed << std::setprecision(2) << tx.amount
                          << std::setw(20) << formatTime(tx.timestamp)
                          << tx.note << "\n";
            }
            std::cout << "\n";
            return true;
        }
    }
    return false;
}

// ============ FILE OPERATIONS ============
void Bank::save() {
    std::ofstream out("bank.dat");
    if (!out) {
        std::cerr << "[✗] Failed to save data.\n";
        return;
    }
    for (const auto& a : accounts) {
        out << a.id << '|' << a.owner << '|' << a.balance << '|' 
            << timeToString(a.created_at) << '\n';
    }
    out.close();
}

void Bank::load() {
    std::ifstream in("bank.dat");
    if (!in) return;
    
    std::string line;
    while (std::getline(in, line)) {
        std::istringstream iss(line);
        Account acc;
        std::string token;

        // Parse: id | owner | balance | created_at_epoch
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
    in.close();
}