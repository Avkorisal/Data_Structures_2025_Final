#include "Bank.h"
#include <iostream>
#include <string>
#include <iomanip>
#include <cstdlib>

int readInt(const std::string& prompt);
double readDouble(const std::string& prompt);
std::string readLine(const std::string& prompt);

void showMenu();
void showAdvancedMenu();
void clearScreen();
void showHeader();
void pause();

int main() {
    Bank bank;
    while (true) {
        clearScreen();
        showHeader();
        showMenu();
        int choice = readInt("\n  >>> Select option: ");
        clearScreen();
        showHeader();

        if (choice == 0) {
            std::cout << "\n  [!] Exiting without saving.\n\n";
            pause();
            return 0;
        }
        if (choice == 99) { 
            bank.save(); 
            std::cout << "\n  [✓] Data saved. Exiting.\n\n";
            pause();
            return 0; 
        }
        if (choice == 100) { 
            showAdvancedMenu(); 
            continue; 
        }

        switch (choice) {
        case 1: { // Create account
            std::cout << "\n╔═══════════════════════════════════════╗\n";
            std::cout << "║        CREATE ACCOUNT                 ║\n";
            std::cout << "╚═══════════════════════════════════════╝\n\n";
            std::string owner = readLine("  Owner name: ");
            double init = readDouble("  Initial deposit: $");
            if (init < 0) {
                std::cout << "\n  [✗] Initial deposit cannot be negative.\n";
                break;
            }
            int id = bank.createAccount(owner, init);
            std::cout << "\n  [✓] Account created successfully!\n";
            std::cout << "  Account ID: " << id << "\n";
            break;
        }
        case 2: { // Deposit
            std::cout << "\n╔═══════════════════════════════════════╗\n";
            std::cout << "║            DEPOSIT                   ║\n";
            std::cout << "╚═══════════════════════════════════════╝\n\n";
            int id = readInt("  Account ID: ");
            double amt = readDouble("  Amount: $");
            if (bank.deposit(id, amt)) 
                std::cout << "\n  [✓] Deposit successful.\n";
            else 
                std::cout << "\n  [✗] Deposit failed. Check account ID or amount.\n";
            break;
        }
        case 3: { // Withdraw
            std::cout << "\n╔═══════════════════════════════════════╗\n";
            std::cout << "║            WITHDRAW                  ║\n";
            std::cout << "╚═══════════════════════════════════════╝\n\n";
            int id = readInt("  Account ID: ");
            double amt = readDouble("  Amount: $");
            if (bank.withdraw(id, amt)) 
                std::cout << "\n  [✓] Withdraw successful.\n";
            else 
                std::cout << "\n  [✗] Withdraw failed. Insufficient balance or invalid account.\n";
            break;
        }
        case 4: { // List accounts
            bank.listAccounts();
            break;
        }
        case 5: { // Transfer
            std::cout << "\n╔═══════════════════════════════════════╗\n";
            std::cout << "║        TRANSFER FUNDS                 ║\n";
            std::cout << "╚═══════════════════════════════════════╝\n\n";
            int from = readInt("  From account ID: ");
            int to = readInt("  To account ID: ");
            double amt = readDouble("  Amount: $");
            if (bank.transfer(from, to, amt)) 
                std::cout << "\n  [✓] Transfer successful.\n";
            else 
                std::cout << "\n  [✗] Transfer failed. Check accounts and balance.\n";
            break;
        }
        case 6: { // Update owner
            std::cout << "\n╔═══════════════════════════════════════╗\n";
            std::cout << "║        UPDATE OWNER                  ║\n";
            std::cout << "╚═══════════════════════════════════════╝\n\n";
            int id = readInt("  Account ID: ");
            std::string owner = readLine("  New owner name: ");
            if (bank.updateAccountOwner(id, owner)) 
                std::cout << "\n  [✓] Owner updated.\n";
            else 
                std::cout << "\n  [✗] Update failed. Account not found.\n";
            break;
        }
        case 7: { // Remove account
            std::cout << "\n╔═══════════════════════════════════════╗\n";
            std::cout << "║        REMOVE ACCOUNT                 ║\n";
            std::cout << "╚═══════════════════════════════════════╝\n\n";
            int id = readInt("  Account ID: ");
            if (bank.removeAccount(id)) 
                std::cout << "\n  [✓] Account removed.\n";
            else 
                std::cout << "\n  [✗] Remove failed. Account not found.\n";
            break;
        }
        case 8: { // Get balance
            std::cout << "\n╔═══════════════════════════════════════╗\n";
            std::cout << "║           GET BALANCE                 ║\n";
            std::cout << "╚═══════════════════════════════════════╝\n\n";
            int id = readInt("  Account ID: ");
            auto b = bank.getBalance(id);
            if (b) 
                std::cout << "\n  [✓] Balance: $" << std::fixed << std::setprecision(2) 
                          << *b << "\n";
            else 
                std::cout << "\n  [✗] Account not found.\n";
            break;
        }
        case 9: { // List by balance
            std::cout << "\n  1) Ascending (LOW to HIGH)\n";
            std::cout << "  2) Descending (HIGH to LOW)\n";
            int opt = readInt("  Select: ");
            bank.listAccountsSortedByBalance(opt == 1);
            break;
        }
        case 10: { // List by date
            std::cout << "\n  1) Oldest first\n";
            std::cout << "  2) Newest first\n";
            int opt = readInt("  Select: ");
            bank.listAccountsSortedByDate(opt == 1);
            break;
        }
        case 11: { // Show history
            std::cout << "\n";
            int id = readInt("  Account ID: ");
            if (!bank.showAccountHistory(id)) 
                std::cout << "\n  [✗] Account not found.\n";
            break;
        }
        default:
            std::cout << "\n  [✗] Unknown option. Please try again.\n\n";
            break;
        }
        pause();
    }
}

void showAdvancedMenu() {
    clearScreen();
    showHeader();
    std::cout << "\n┌────────────────────────────────────────┐\n";
    std::cout << "│     ADVANCED FEATURES - QUEUE & STACK  │\n";
    std::cout << "└────────────────────────────────────────┘\n";
    std::cout << "│                                        │\n";
    std::cout << "│  QUEUE - Pending Transactions:         │\n";
    std::cout << "│    1) Queue pending transaction        │\n";
    std::cout << "│    2) Process pending transaction      │\n";
    std::cout << "│    3) List pending transactions        │\n";
    std::cout << "│                                        │\n";
    std::cout << "│  QUEUE - Withdrawal Requests:          │\n";
    std::cout << "│    4) Request withdrawal               │\n";
    std::cout << "│    5) Process withdrawal request       │\n";
    std::cout << "│    6) List withdrawal requests         │\n";
    std::cout << "│                                        │\n";
    std::cout << "│  STACK - Undo/Redo Operations:         │\n";
    std::cout << "│    7) Undo last operation              │\n";
    std::cout << "│    8) Redo last operation              │\n";
    std::cout << "│                                        │\n";
    std::cout << "│    0) Back to main menu                │\n";
    std::cout << "│                                        │\n";
    std::cout << "└────────────────────────────────────────┘\n";
    
    int choice = readInt("\n  >>> Select option: ");
    clearScreen();
    showHeader();
    
    static Bank bank;
    
    switch (choice) {
    case 1: { // Queue transaction
        std::cout << "\n╔═══════════════════════════════════════╗\n";
        std::cout << "║     QUEUE PENDING TRANSACTION         ║\n";
        std::cout << "╚═══════════════════════════════════════╝\n\n";
        int id = readInt("  Account ID: ");
        double amt = readDouble("  Amount: $");
        std::cout << "\n  Transaction type:\n";
        std::cout << "    1) Deposit\n";
        std::cout << "    2) Withdraw\n";
        std::cout << "    3) Transfer\n";
        int type = readInt("  Select: ");
        
        if (type == 1) bank.queueTransaction(id, amt, "DEPOSIT");
        else if (type == 2) bank.queueTransaction(id, amt, "WITHDRAW");
        else if (type == 3) {
            int toId = readInt("  To account ID: ");
            bank.queueTransaction(id, amt, "TRANSFER", toId);
        }
        std::cout << "\n  [✓] Transaction queued.\n";
        break;
    }
    case 2: { // Process pending
        if (bank.processPendingTransaction()) 
            std::cout << "\n  [✓] Pending transaction processed.\n";
        else 
            std::cout << "\n  [✗] No pending transactions.\n";
        break;
    }
    case 3: { // List pending
        bank.listPendingTransactions();
        break;
    }
    case 4: { // Request withdrawal
        std::cout << "\n╔═══════════════════════════════════════╗\n";
        std::cout << "║      REQUEST WITHDRAWAL               ║\n";
        std::cout << "╚═══════════════════════════════════════╝\n\n";
        int id = readInt("  Account ID: ");
        double amt = readDouble("  Amount: $");
        bank.requestWithdrawal(id, amt);
        std::cout << "\n  [✓] Withdrawal request queued.\n";
        break;
    }
    case 5: { // Process withdrawal
        if (bank.processWithdrawalRequest()) 
            std::cout << "\n  [✓] Withdrawal request processed.\n";
        else 
            std::cout << "\n  [✗] No withdrawal requests.\n";
        break;
    }
    case 6: { // List withdrawals
        bank.listWithdrawalRequests();
        break;
    }
    case 7: { // Undo
        if (bank.undo()) 
            std::cout << "\n  [✓] Operation undone.\n";
        else 
            std::cout << "\n  [✗] Nothing to undo.\n";
        break;
    }
    case 8: { // Redo
        if (bank.redo()) 
            std::cout << "\n  [✓] Operation redone.\n";
        else 
            std::cout << "\n  [✗] Nothing to redo.\n";
        break;
    }
    case 0:
        return;
    default:
        std::cout << "\n  [✗] Unknown option.\n";
    }
    pause();
}

void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void showHeader() {
    std::cout << "\n========================================\n";
    std::cout << "           BANK MANAGEMENT SYSTEM       \n";
    std::cout << "     Data Structures: Queue · Stack · List\n";
    std::cout << "========================================\n\n";
}

void showMenu() {
    std::cout << "MAIN MENU\n";
    std::cout << "----------------------------------------\n";
    std::cout << "  1)  Create account\n";
    std::cout << "  2)  Deposit\n";
    std::cout << "  3)  Withdraw\n";
    std::cout << "  4)  List all accounts\n";
    std::cout << "  5)  Transfer funds\n";
    std::cout << "  6)  Update account owner\n";
    std::cout << "  7)  Remove account\n";
    std::cout << "  8)  Get balance\n";
    std::cout << "  9)  List by balance\n";
    std::cout << " 10)  List by creation date\n";
    std::cout << " 11)  Show account history\n";
    std::cout << "----------------------------------------\n";
    std::cout << "100)  Advanced Features (Queue/Stack)\n";
    std::cout << " 99)  Save and exit\n";
    std::cout << "  0)  Exit without saving\n";
    std::cout << "----------------------------------------\n";
}

void pause() {
    std::cout << "\n  Press Enter to continue...";
    std::cin.ignore(10000, '\n');
}