#include <iostream>
#include <string>
#include <stdexcept>


int readInt(const std::string& prompt) {
	while (true) {
		std::cout << prompt;
		std::string line;
		if (!getline(std::cin, line)) return -1;
		try {
			size_t pos;
			int v = stoi(line, &pos);
			if (pos != line.size()) throw std::invalid_argument("extra");
			return v;
		}
		catch (...) { std::cout << "Invalid integer.\n"; }
	}
}


double readDouble(const std::string& prompt) {
	while (true) {
		std::cout << prompt;
		std::string line;
		if (!getline(std::cin, line)) return -1;
		try {
			size_t pos;
			double v = stod(line, &pos);
			if (pos != line.size()) throw std::invalid_argument("extra");
			return v;
		}
		catch (...) { std::cout << "Invalid number.\n"; }
	}
}


std::string readLine(const std::string& prompt) {
	std::cout << prompt;
	std::string s;
	getline(std::cin, s);
	return s;
}