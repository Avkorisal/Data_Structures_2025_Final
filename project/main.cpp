#include "Bank.h"
#include <iostream>
#include <string>

int readInt(const std::string& prompt);
double readDouble(const std::string& prompt);
std::string readLine(const std::string& prompt);

void showMenu();

int main() {
    Bank bank;
    while (true) {
        showMenu();
        int choice = readInt("Select option: ");
        if (choice == 0) {
            std::cout << "Exiting without saving.\n";
            return 0;
        }
        if (choice == 12) { bank.save(); std::cout << "Saved. Exiting.\n"; return 0; }

        switch (choice) {
        case 1: { // Create account
            std::string owner = readLine("Owner name: ");
            double init = readDouble("Initial deposit: ");
            int id = bank.createAccount(owner, init);
            std::cout << "Account created with ID " << id << '\n';
            break;
        }
        case 2: { // Deposit
            int id = readInt("Account ID: ");
            double amt = readDouble("Amount: ");
            if (bank.deposit(id, amt)) std::cout << "Deposit successful.\n";
            else std::cout << "Deposit failed.\n";
            break;
        }
        case 3: { // Withdraw
            int id = readInt("Account ID: ");
            double amt = readDouble("Amount: ");
            if (bank.withdraw(id, amt)) std::cout << "Withdraw successful.\n";
            else std::cout << "Withdraw failed.\n";
            break;
        }
        case 4: { // List accounts
            bank.listAccounts();
            break;
        }
        case 5: { // Transfer
            int from = readInt("From account ID: ");
            int to = readInt("To account ID: ");
            double amt = readDouble("Amount: ");
            if (bank.transfer(from, to, amt)) std::cout << "Transfer successful.\n";
            else std::cout << "Transfer failed.\n";
            break;
        }
        case 6: { // Update owner
            int id = readInt("Account ID: ");
            std::string owner = readLine("New owner name: ");
            if (bank.updateAccountOwner(id, owner)) std::cout << "Owner updated.\n";
            else std::cout << "Update failed.\n";
            break;
        }
        case 7: { // Remove account
            int id = readInt("Account ID: ");
            if (bank.removeAccount(id)) std::cout << "Account removed.\n";
            else std::cout << "Remove failed.\n";
            break;
        }
        case 8: { // Get balance
            int id = readInt("Account ID: ");
            auto b = bank.getBalance(id);
            if (b) std::cout << "Balance: " << *b << '\n';
            else std::cout << "Account not found.\n";
            break;
        }
        case 9: { // List by balance
            int opt = readInt("1) Ascending  2) Descending : ");
            bank.listAccountsSortedByBalance(opt == 1);
            break;
        }
        case 10: { // List by date
            int opt = readInt("1) Oldest first  2) Newest first : ");
            bank.listAccountsSortedByDate(opt == 1);
            break;
        }
        case 11: { // Show history
            int id = readInt("Account ID: ");
            if (!bank.showAccountHistory(id)) std::cout << "Account not found.\n";
            break;
        }
        default:
            std::cout << "Unknown option.\n";
            break;
        }
    }
}

// Minimal showMenu implementation to satisfy linker; replace with your menu UI.
void showMenu() {
    std::cout << "\n--- Bank Menu ---\n";
    std::cout << "1) Create account\n";
    std::cout << "2) Deposit\n";
    std::cout << "3) Withdraw\n";
    std::cout << "4) List accounts\n";
    std::cout << "5) Transfer\n";
    std::cout << "6) Update owner\n";
    std::cout << "7) Remove account\n";
    std::cout << "8) Get balance\n";
    std::cout << "9) List by balance\n";
    std::cout << "10) List by date\n";
    std::cout << "11) Show account history\n";
    std::cout << "12) Save and exit\n";
    std::cout << "0) Exit without saving\n";
}