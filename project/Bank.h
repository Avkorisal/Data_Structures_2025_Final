#pragma once
#include "Account.h"
#include <optional>
#include <string>
#include <vector>


class Bank {
private:
	std::vector<Account> accounts;
	int nextId = 1;
	const std::string accountsFile = "accounts.csv";
	const std::string txFile = "transactions.csv";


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


	void listAccounts() const;
	void listAccountsSortedByBalance(bool ascending = true) const;
	void listAccountsSortedByDate(bool oldestFirst = true) const;
	bool showAccountHistory(int id) const;


	void save();
	void load();
};