
// Last In, First Out: the most recent cancellation is on top and is
// the first one to be undone.

#ifndef EVENTPRO_UNDO_STACK_H
#define EVENTPRO_UNDO_STACK_H

#include <stack>
#include <string>
#include <vector>

using namespace std;

struct CancelRecord {
    int eventId;
    int seat;
    string username;
    double refund;
};

class UndoStack {
private:
    stack<CancelRecord> records;

public:
    bool empty() const { return records.empty(); }
    int size() const { return (int)records.size(); }

    void push(const CancelRecord& record) {
        records.push(record);
    }

    CancelRecord top() const {
        return records.top();
    }

    void pop() {
        if (!records.empty()) records.pop();
    }

    // Newest cancellation first (top of stack first).
    vector<CancelRecord> toVector() const {
        vector<CancelRecord> history;
        stack<CancelRecord> copy = records;
        while (!copy.empty()) {
            history.push_back(copy.top());
            copy.pop();
        }
        return history;
    }

    // Remove every undo record that belongs to a cancelled event.
    int removeEventRecords(int eventId) {
        vector<CancelRecord> kept;
        int removed = 0;

        while (!records.empty()) {
            CancelRecord record = records.top();
            records.pop();
            if (record.eventId == eventId) removed++;
            else kept.push_back(record);
        }

        for (int i = (int)kept.size() - 1; i >= 0; i--) {
            records.push(kept[i]);
        }
        return removed;
    }
};

#endif
