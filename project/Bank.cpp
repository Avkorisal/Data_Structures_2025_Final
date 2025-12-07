#include "Bank.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <iostream>

// Use the same clock type as Account/Transaction
using Clock = std::chrono::system_clock;

// Convert time_point to an integer string (epoch seconds) for stable save/load.
static std::string timeToString(std::chrono::system_clock::time_point t) {
    time_t tt = Clock::to_time_t(t);
    return std::to_string(static_cast<long long>(tt));
}

// Human-readable time formatting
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
    (*a)->balance += amount;
    (*a)->addTx({ TxType::DEPOSIT, amount, Clock::now(), "Deposit" });
    return true;
}

bool Bank::withdraw(int id, double amount) {
    if (amount <= 0) return false;
    auto a = findAccountPtr(id);
    if (!a) return false;
    // Prevent overdraft
    if ((*a)->balance < amount) return false;
    (*a)->balance -= amount;
    (*a)->addTx({ TxType::WITHDRAW, amount, Clock::now(), "Withdraw" });
    return true;
}

// Transfer money between accounts (atomic from user's perspective).
bool Bank::transfer(int fromId, int toId, double amount) {
    if (amount <= 0) return false;
    if (fromId == toId) return false;
    auto fa = findAccountPtr(fromId);
    auto ta = findAccountPtr(toId);
    if (!fa || !ta) return false;
    if ((*fa)->balance < amount) return false;
    // perform transfer
    (*fa)->balance -= amount;
    (*ta)->balance += amount;
    auto now = Clock::now();
    (*fa)->addTx({ TxType::TRANSFER_OUT, amount, now, "Transfer to " + std::to_string(toId) });
    (*ta)->addTx({ TxType::TRANSFER_IN, amount, now, "Transfer from " + std::to_string(fromId) });
    return true;
}

// Print simple account list
void Bank::listAccounts() const {
    std::cout << "ID | Owner | Balance | Created\n";
    for (const auto& a : accounts) {
        std::cout << a.id << " | " << a.owner << " | " << a.balance << " | " << formatTime(a.created_at) << '\n';
    }
}

// Print accounts sorted by balance
void Bank::listAccountsSortedByBalance(bool ascending) const {
    std::vector<std::reference_wrapper<const Account>> refs;
    refs.reserve(accounts.size());
    for (const auto& a : accounts) refs.push_back(std::cref(a));
    std::sort(refs.begin(), refs.end(), [&](auto const& lhs, auto const& rhs) {
        if (ascending) return lhs.get().balance < rhs.get().balance;
        return lhs.get().balance > rhs.get().balance;
    });
    std::cout << "ID | Owner | Balance | Created\n";
    for (const auto& r : refs) {
        const auto& a = r.get();
        std::cout << a.id << " | " << a.owner << " | " << a.balance << " | " << formatTime(a.created_at) << '\n';
    }
}

// Print accounts sorted by creation date
void Bank::listAccountsSortedByDate(bool oldestFirst) const {
    std::vector<std::reference_wrapper<const Account>> refs;
    refs.reserve(accounts.size());
    for (const auto& a : accounts) refs.push_back(std::cref(a));
    std::sort(refs.begin(), refs.end(), [&](auto const& lhs, auto const& rhs) {
        if (oldestFirst) return lhs.get().created_at < rhs.get().created_at;
        return lhs.get().created_at > rhs.get().created_at;
    });
    std::cout << "ID | Owner | Balance | Created\n";
    for (const auto& r : refs) {
        const auto& a = r.get();
        std::cout << a.id << " | " << a.owner << " | " << a.balance << " | " << formatTime(a.created_at) << '\n';
    }
}

// Show transaction history for one account
bool Bank::showAccountHistory(int id) const {
    for (const auto& a : accounts) {
        if (a.id == id) {
            std::cout << "History for account " << a.id << " (" << a.owner << ")\n";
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
        // Save epoch seconds for created_at so load can parse reliably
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
}