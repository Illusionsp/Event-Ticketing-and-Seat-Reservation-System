#ifndef WAITLISTQUEUE_H
#define WAITLISTQUEUE_H

#include <string>
#include <vector>

struct WaitlistNode {
    std::string username;
    WaitlistNode* next;
};

class WaitlistQueue {
private:
    WaitlistNode* front;
    WaitlistNode* rear;
    int count;

public:
    WaitlistQueue() : front(nullptr), rear(nullptr), count(0) {}

    ~WaitlistQueue() {
        clear();
    }

    WaitlistQueue(const WaitlistQueue&) = delete;
    WaitlistQueue& operator=(const WaitlistQueue&) = delete;

    bool enqueue(const std::string& username) {
        if (username.empty() || contains(username)) return false;
        WaitlistNode* newNode = new WaitlistNode{username, nullptr};
        if (rear == nullptr) {
            front = newNode;
            rear = newNode;
        } else {
            rear->next = newNode;
            rear = newNode;
        }
        count++;
        return true;
    }

    std::string dequeue() {
        if (front == nullptr) return "";
        WaitlistNode* oldFront = front;
        std::string username = oldFront->username;
        front = front->next;
        if (front == nullptr) rear = nullptr;
        delete oldFront;
        count--;
        return username;
    }

    std::string peek() const {
        if (front == nullptr) return "";
        return front->username;
    }

    bool isEmpty() const { return front == nullptr; }

    int size() const { return count; }

    bool contains(const std::string& username) const {
        for (WaitlistNode* current = front; current != nullptr; current = current->next) {
            if (current->username == username) return true;
        }
        return false;
    }

    int positionOf(const std::string& username) const {
        int position = 1;
        for (WaitlistNode* current = front; current != nullptr; current = current->next) {
            if (current->username == username) return position;
            position++;
        }
        return 0;
    }

    bool removeUser(const std::string& username) {
        WaitlistNode* current = front;
        WaitlistNode* previous = nullptr;
        while (current != nullptr) {
            if (current->username == username) {
                if (previous == nullptr) front = current->next;
                else previous->next = current->next;
                if (current == rear) rear = previous;
                delete current;
                count--;
                return true;
            }
            previous = current;
            current = current->next;
        }
        return false;
    }

    std::vector<std::string> toVector() const {
        std::vector<std::string> people;
        for (WaitlistNode* current = front; current != nullptr; current = current->next) {
            people.push_back(current->username);
        }
        return people;
    }

    void clear() {
        while (front != nullptr) {
            WaitlistNode* nextNode = front->next;
            delete front;
            front = nextNode;
        }
        rear = nullptr;
        count = 0;
    }
};

#endif
