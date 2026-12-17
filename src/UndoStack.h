#ifndef UNDOSTACK_H
#define UNDOSTACK_H

#include <string>
#include <vector>

struct CancelRecord {
    int eventId;
    int seatNumber;
    std::string username;
    double refundAmount;
};

struct UndoNode {
    CancelRecord record;
    UndoNode* next;
};

class UndoStack {
private:
    UndoNode* topPtr;
    int count;

public:
    UndoStack() {
        topPtr = NULL;
        count = 0;
    }

    ~UndoStack() {
        clear();
    }

    bool isEmpty() const {
        return (topPtr == NULL);
    }

    int size() const {
        return count;
    }

    void push(CancelRecord rec) {
        UndoNode* newNode = new UndoNode;
        newNode->record = rec;
        newNode->next = topPtr;
        topPtr = newNode;
        count++;
    }

    bool pop(CancelRecord& output) {
        if (isEmpty()) return false;

        UndoNode* temp = topPtr;
        output = temp->record;
        topPtr = topPtr->next;
        delete temp;
        count--;
        return true;
    }

    bool peek(CancelRecord& output) const {
        if (isEmpty()) return false;
        output = topPtr->record;
        return true;
    }

    std::vector<CancelRecord> toVector() const {
        std::vector<CancelRecord> history;
        UndoNode* temp = topPtr;
        while (temp != NULL) {
            history.push_back(temp->record);
            temp = temp->next;
        }
        return history;
    }

    int removeEventRecords(int eventId) {
        int removed = 0;
        UndoNode* current = topPtr;
        UndoNode* previous = NULL;

        while (current != NULL) {
            UndoNode* nextNode = current->next;
            if (current->record.eventId == eventId) {
                if (previous == NULL) topPtr = nextNode;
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
        while (topPtr != NULL) {
            UndoNode* temp = topPtr;
            topPtr = topPtr->next;
            delete temp;
        }
        count = 0;
    }
};

#endif
