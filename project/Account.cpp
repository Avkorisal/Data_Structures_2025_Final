#include "Account.h"
Account::Account(int i, std::string o, double b, std::chrono::system_clock::time_point ts)
    : id(i), owner(std::move(o)), balance(b), created_at(ts) {
    history.emplace_back(TxType::CREATE, b, ts, "Account created");
}
void Account::addTx(const Transaction& tx) {
    history.push_back(tx);
    if (history.size() > MAX_HISTORY) history.pop_front();
}