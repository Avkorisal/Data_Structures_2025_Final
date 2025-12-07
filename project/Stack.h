#pragma once
#include <vector>
#include <stdexcept>

template <typename T>
class Stack {
private:
    std::vector<T> items;

public:
    // Push element onto stack
    void push(const T& item) {
        items.push_back(item);
    }

    // Pop and return element from stack
    T pop() {
        if (isEmpty()) throw std::out_of_range("Stack is empty");
        T item = items.back();
        items.pop_back();
        return item;
    }

    // View top element without removing
    T peek() const {
        if (isEmpty()) throw std::out_of_range("Stack is empty");
        return items.back();
    }

    // Check if stack is empty
    bool isEmpty() const {
        return items.empty();
    }

    // Get stack size
    int size() const {
        return items.size();
    }

    // Clear stack
    void clear() {
        items.clear();
    }
};