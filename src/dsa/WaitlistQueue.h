#ifndef WAITLISTQUEUE_H
#define WAITLISTQUEUE_H

#include <string>
#include <vector>

struct WaitNode {
    std::string username;
    WaitNode* next;
};

class WaitlistQueue {
private:
    WaitNode* front;
    WaitNode* rear;
    int count;

public:
    WaitlistQueue() {
        front = NULL;
        rear = NULL;
        count = 0;
    }

    ~WaitlistQueue() {
        clear();
    }

    bool isEmpty() const {
        return (front == NULL);
    }

    int size() const {
        return count;
    }

    bool contains(std::string username) const {
        WaitNode* temp = front;
        while (temp != NULL) {
            if (temp->username == username) return true;
            temp = temp->next;
        }
        return false;
    }

    bool enqueue(std::string username) {
        if (username == "" || contains(username)) return false;

        WaitNode* newNode = new WaitNode;
        newNode->username = username;
        newNode->next = NULL;

        if (rear == NULL) {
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
        if (isEmpty()) return "";

        WaitNode* temp = front;
        std::string name = temp->username;
        front = front->next;
        if (front == NULL) rear = NULL;
        delete temp;
        count--;
        return name;
    }

    std::string peek() const {
        if (isEmpty()) return "";
        return front->username;
    }

    int positionOf(std::string username) const {
        int pos = 1;
        WaitNode* temp = front;
        while (temp != NULL) {
            if (temp->username == username) return pos;
            temp = temp->next;
            pos++;
        }
        return 0;
    }

    bool removeUser(std::string username) {
        WaitNode* current = front;
        WaitNode* previous = NULL;

        while (current != NULL) {
            if (current->username == username) {
                if (previous == NULL) front = current->next;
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
        WaitNode* temp = front;
        while (temp != NULL) {
            people.push_back(temp->username);
            temp = temp->next;
        }
        return people;
    }

    void clear() {
        while (front != NULL) {
            WaitNode* temp = front;
            front = front->next;
            delete temp;
        }
        rear = NULL;
        count = 0;
    }
};

#endif
