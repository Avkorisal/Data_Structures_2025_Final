#pragma once
#include <string>
#include <vector>
#include <chrono>
#include <deque>


enum class TxType { CREATE, DEPOSIT, WITHDRAW, TRANSFER_IN, TRANSFER_OUT, UPDATE, DELETE };


struct Transaction {
	TxType type;
	double amount;
	std::chrono::system_clock::time_point timestamp;
	std::string note;
	Transaction() = default;
	Transaction(TxType t, double a, std::chrono::system_clock::time_point ts, std::string n = "")
		: type(t), amount(a), timestamp(ts), note(n) {
	}
};


struct Account {
	int id;
	std::string owner;
	double balance;
	std::chrono::system_clock::time_point created_at;
	std::deque<Transaction> history;
	static constexpr size_t MAX_HISTORY = 500;


	Account() = default;
	Account(int i, std::string o, double b, std::chrono::system_clock::time_point ts);
	void addTx(const Transaction& tx);
};