#pragma once
#include "Account.h"
#include "Queue.h"
#include "Stack.h"
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
#include <queue>

// Pending transaction request
struct PendingTransaction {
    int fromId;
    double amount;
    std::string type; // "WITHDRAW" or "TRANSFER"
    int toId = -1; // For transfers
    std::chrono::system_clock::time_point timestamp;
};

// Undo/Redo operation
struct UndoRedoOp {
    int accountId;
    double oldBalance;
    double newBalance;
    std::string operation;
    std::chrono::system_clock::time_point timestamp;
};

// define comparator for priority (example: larger amount first)
struct WithdrawReq { int accountId; double amount; std::chrono::system_clock::time_point ts; };
struct WithdrawCmp { bool operator()(WithdrawReq const& a, WithdrawReq const& b) const {
    // highest amount first, tie-breaker earlier timestamp
    if (a.amount != b.amount) return a.amount < b.amount;
    return a.ts > b.ts;
}};

class Bank {
private:
    std::unordered_map<int, Account> accountsMap;  // O(1) lookup
    std::vector<int> creationOrder;                // O(n) iteration in order
    int nextId = 1;
    const std::string accountsFile = "accounts.csv";
    const std::string txFile = "transactions.csv";

    // Data structures for special operations
    Queue<PendingTransaction> pendingTransactions;
    Stack<UndoRedoOp> undoStack;
    Stack<UndoRedoOp> redoStack;
    Queue<PendingTransaction> withdrawalRequests;
    std::priority_queue<WithdrawReq, std::vector<WithdrawReq>, WithdrawCmp> withdrawPriority;

    std::optional<Account*> findAccountPtr(int id);

public:
    Bank();
    ~Bank();

    int createAccount(const std::string& owner, double initialDeposit);
    bool updateAccountOwner(int id, const std::string& newOwner);
    bool removeAccount(int id);
    std::optional<double> getBalance(int id);
    bool deposit(int id, double amount);
    bool withdraw(int id, double amount);
    bool transfer(int fromId, int toId, double amount);

    // Queue operations for pending transactions
    void queueTransaction(int fromId, double amount, const std::string& type, int toId = -1);
    bool processPendingTransaction();
    void listPendingTransactions() const;
    int getPendingTransactionCount() const;

    // Queue operations for withdrawal requests
    void requestWithdrawal(int accountId, double amount);
    bool processWithdrawalRequest();
    void listWithdrawalRequests() const;

    // Stack operations for undo/redo
    bool undo();
    bool redo();
    void recordOperation(int accountId, double oldBalance, double newBalance, const std::string& op);
    bool hasUndoAvailable() const;
    bool hasRedoAvailable() const;

    void listAccounts() const;
    void listAccountsSortedByBalance(bool ascending = true) const;
    void listAccountsSortedByDate(bool oldestFirst = true) const;
    bool showAccountHistory(int id) const;

    void save();
    void load();
};