
// First In, First Out: the first person who joined the waitlist is the
// first person promoted when a seat becomes free.

#ifndef EVENTPRO_WAITLIST_QUEUE_H
#define EVENTPRO_WAITLIST_QUEUE_H

#include <queue>
#include <string>

using namespace std;

class WaitlistQueue {
private:
    queue<string> people;

public:
    bool isEmpty() const { return people.empty(); }
    int size() const { return (int)people.size(); }

    string front() const {
        if (people.empty()) return "";
        return people.front();
    }

    void push(const string& username) {
        people.push(username);
    }

    string dequeue() {
        if (people.empty()) return "";
        string username = people.front();
        people.pop();
        return username;
    }

    void clear() {
        while (!people.empty()) people.pop();
    }

    bool contains(const string& username) const {
        queue<string> copy = people;
        while (!copy.empty()) {
            if (copy.front() == username) return true;
            copy.pop();
        }
        return false;
    }

    int positionOf(const string& username) const {
        queue<string> copy = people;
        int position = 1;
        while (!copy.empty()) {
            if (copy.front() == username) return position;
            copy.pop();
            position++;
        }
        return 0;
    }

    // Join the back of the line. Returns false if already waiting.
    bool enqueue(const string& username) {
        if (username.empty() || contains(username)) return false;
        people.push(username);
        return true;
    }

    // Leave the line, keeping the order of everyone else.
    bool removeUser(const string& username) {
        queue<string> rebuilt;
        bool removed = false;
        while (!people.empty()) {
            string name = people.front();
            people.pop();
            if (name == username) removed = true;
            else rebuilt.push(name);
        }
        people = rebuilt;
        return removed;
    }
};

#endif
