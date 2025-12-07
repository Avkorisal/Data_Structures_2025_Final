#include <iostream>
#include <string>
#include <stdexcept>

// Reads an integer from stdin with a prompt.
// Re-prompts on invalid input. Returns -1 if EOF is reached.
// Uses stoi and checks that the whole line was consumed.
int readInt(const std::string& prompt) {
    while (true) {
        std::cout << prompt;
        std::string line;
        if (!getline(std::cin, line)) return -1; // EOF or error => signal with -1
        try {
            size_t pos;
            int v = stoi(line, &pos);
            // Ensure there are no trailing characters after the number
            if (pos != line.size()) throw std::invalid_argument("extra");
            return v;
        }
        catch (...) { std::cout << "Invalid integer.\n"; } // Any parse error -> retry
    }
}


// Reads a double (floating-point) from stdin with a prompt.
// Re-prompts on invalid input. Returns -1 if EOF is reached.
// Uses stod and enforces full-line consumption of the numeric token.
double readDouble(const std::string& prompt) {
    while (true) {
        std::cout << prompt;
        std::string line;
        if (!getline(std::cin, line)) return -1; // EOF or error => signal with -1
        try {
            size_t pos;
            double v = stod(line, &pos);
            // Ensure there are no trailing characters after the number
            if (pos != line.size()) throw std::invalid_argument("extra");
            return v;
        }
        catch (...) { std::cout << "Invalid number.\n"; } // Any parse error -> retry
    }
}


// Reads a full line of text from stdin after printing the prompt.
// Returns the line (empty string allowed). If EOF occurs getline will set s to empty.
std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string s;
    getline(std::cin, s);
    return s;
}