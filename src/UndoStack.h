#ifndef UNDOSTACK_H
#define UNDOSTACK_H

#include <string>
#include <vector>

struct CancelRecord {
    int eventId = 0;
    int seatNumber = 0;
    std::string username;
    double refundAmount = 0.0;
};

struct UndoNode {
    CancelRecord record;
    UndoNode* next;
};

class UndoStack {
private:
    UndoNode* top;
    int count;

public:
    UndoStack() : top(nullptr), count(0) {}

    ~UndoStack() {
        clear();
    }

    UndoStack(const UndoStack&) = delete;
    UndoStack& operator=(const UndoStack&) = delete;

    void push(const CancelRecord& record) {
        UndoNode* newNode = new UndoNode{record, top};
        top = newNode;
        count++;
    }

    bool pop(CancelRecord& output) {
        if (top == nullptr) return false;
        UndoNode* oldTop = top;
        output = oldTop->record;
        top = top->next;
        delete oldTop;
        count--;
        return true;
    }

    bool peek(CancelRecord& output) const {
        if (top == nullptr) return false;
        output = top->record;
        return true;
    }

    bool isEmpty() const { return top == nullptr; }

    int size() const { return count; }

    std::vector<CancelRecord> toVector() const {
        std::vector<CancelRecord> history;
        for (UndoNode* current = top; current != nullptr; current = current->next) {
            history.push_back(current->record);
        }
        return history;
    }

    int removeEventRecords(int eventId) {
        int removed = 0;
        UndoNode* current = top;
        UndoNode* previous = nullptr;
        while (current != nullptr) {
            UndoNode* nextNode = current->next;
            if (current->record.eventId == eventId) {
                if (previous == nullptr) top = nextNode;
                else previous->next = nextNode;
                delete current;
                count--;
                removed++;
            } else {
                previous = current;
            }
            current = nextNode;
        }
        return removed;
    }

    void clear() {
        while (top != nullptr) {
            UndoNode* nextNode = top->next;
            delete top;
            top = nextNode;
        }
        count = 0;
    }
};

#endif
