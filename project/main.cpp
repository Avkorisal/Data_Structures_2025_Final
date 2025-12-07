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
		if (choice == 0) return 0;
		if (choice == 12) { bank.save(); return 0; }
		// switch logic same as original
	}
}