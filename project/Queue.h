#pragma once
#include <vector>
#include <stdexcept>

template <typename T>
class Queue {
private:
    std::vector<T> items;
    size_t front = 0;  // Change from int to size_t

public:
    // Add element to back of queue
    void enqueue(const T& item) {
        items.push_back(item);
    }

    // Remove and return element from front of queue
    T dequeue() {
        if (isEmpty()) throw std::out_of_range("Queue is empty");
        return items[front++];
    }

    // View front element without removing
    T peek() const {
        if (isEmpty()) throw std::out_of_range("Queue is empty");
        return items[front];
    }

    // Check if queue is empty
    bool isEmpty() const {
        return front >= items.size();
    }

    // Get queue size
    int size() const {
        return items.size() - front;
    }

    // Clear queue
    void clear() {
        items.clear();
        front = 0;
    }
};