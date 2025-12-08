#include <iostream>
#include <string>
#include <stdexcept>

// Reads an integer from stdin with a prompt.
// Re-prompts on invalid input. Returns -1 if EOF is reached.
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
        catch (...) { 
            std::cout << "  [✗] Invalid integer. Try again.\n"; 
        }
    }
}

// Reads a double (floating-point) from stdin with a prompt.
// Re-prompts on invalid input. Returns -1 if EOF is reached.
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
        catch (...) { 
            std::cout << "  [✗] Invalid number. Try again.\n"; 
        }
    }
}

// Reads a full line of text from stdin after printing the prompt.
// Returns the line (empty string allowed).
std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string s;
    getline(std::cin, s);
    return s;
}