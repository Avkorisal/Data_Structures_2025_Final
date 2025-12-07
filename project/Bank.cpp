#include "Bank.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <iostream>


using Clock = std::chrono::system_clock;


static std::string timeToString(std::chrono::system_clock::time_point t) {
	time_t tt = Clock::to_time_t(t);
	char buf[64];
	strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&tt));
	return std::string(buf);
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
}