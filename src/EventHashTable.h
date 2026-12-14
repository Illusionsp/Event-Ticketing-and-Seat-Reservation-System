#ifndef EVENTHASHTABLE_H
#define EVENTHASHTABLE_H

#include <string>
#include <vector>
#include <algorithm>
#include <cctype>
#include "SeatBST.h"
#include "WaitlistQueue.h"
#include "VIPQueue.h"

struct Event {
    int id = 0;
    std::string name;
    std::string venue;
    std::string category;
    std::string date;
    double price = 0.0;
    int totalSeats = 0;
    int ticketsSold = 0;
    double revenue = 0.0;
    bool isCancelled = false;
    SeatBST* seats = nullptr;
    WaitlistQueue* waitlist = nullptr;
    VIPQueue* vipQueue = nullptr;
};

struct EventNode {
    Event* event;
    EventNode* next;
};

class EventHashTable {
private:
    static const int TABLE_SIZE = 11;
    EventNode* buckets[TABLE_SIZE];
    int eventCount;

    int hashFunction(int eventId) const {
        if (eventId < 0) eventId = -eventId;
        return eventId % TABLE_SIZE;
    }

    static std::string toLower(const std::string& text) {
        std::string result = text;
        for (char& letter : result) {
            letter = static_cast<char>(std::tolower(static_cast<unsigned char>(letter)));
        }
        return result;
    }

    static bool compareById(const Event* first, const Event* second) {
        return first->id < second->id;
    }

    static bool compareByDate(const Event* first, const Event* second) {
        if (first->date != second->date) return first->date < second->date;
        return first->id < second->id;
    }

public:
    EventHashTable() : eventCount(0) {
        for (int index = 0; index < TABLE_SIZE; index++) {
            buckets[index] = nullptr;
        }
    }

    ~EventHashTable() {
        clear();
    }

    EventHashTable(const EventHashTable&) = delete;
    EventHashTable& operator=(const EventHashTable&) = delete;

    bool insert(Event* newEvent) {
        if (newEvent == nullptr) return false;
        if (find(newEvent->id) != nullptr) return false;
        int index = hashFunction(newEvent->id);
        EventNode* newNode = new EventNode{newEvent, buckets[index]};
        buckets[index] = newNode;
        eventCount++;
        return true;
    }

    Event* find(int eventId) const {
        int index = hashFunction(eventId);
        EventNode* current = buckets[index];
        while (current != nullptr) {
            if (current->event->id == eventId) return current->event;
            current = current->next;
        }
        return nullptr;
    }

    bool remove(int eventId) {
        int index = hashFunction(eventId);
        EventNode* current = buckets[index];
        EventNode* previous = nullptr;
        while (current != nullptr) {
            if (current->event->id == eventId) {
                if (previous == nullptr) buckets[index] = current->next;
                else previous->next = current->next;
                delete current;
                eventCount--;
                return true;
            }
            previous = current;
            current = current->next;
        }
        return false;
    }

    std::vector<Event*> getAllEvents() const {
        std::vector<Event*> allEvents;
        for (int index = 0; index < TABLE_SIZE; index++) {
            for (EventNode* node = buckets[index]; node != nullptr; node = node->next) {
                allEvents.push_back(node->event);
            }
        }
        std::sort(allEvents.begin(), allEvents.end(), compareById);
        return allEvents;
    }

    std::vector<Event*> findByCategory(const std::string& category) const {
        std::vector<Event*> matches;
        std::string wanted = toLower(category);
        std::vector<Event*> allEvents = getAllEvents();
        for (Event* candidate : allEvents) {
            if (toLower(candidate->category) == wanted) {
                matches.push_back(candidate);
            }
        }
        return matches;
    }

    std::vector<std::string> getCategories() const {
        std::vector<std::string> categories;
        std::vector<Event*> allEvents = getAllEvents();
        for (Event* current : allEvents) {
            bool alreadyListed = false;
            for (const std::string& existing : categories) {
                if (toLower(existing) == toLower(current->category)) alreadyListed = true;
            }
            if (!alreadyListed) categories.push_back(current->category);
        }
        return categories;
    }

    std::vector<Event*> findByDateRange(const std::string& fromDate,
                                        const std::string& toDate) const {
        std::vector<Event*> allEvents = getAllEvents();
        std::sort(allEvents.begin(), allEvents.end(), compareByDate);
        std::vector<Event*> matches;
        for (Event* candidate : allEvents) {
            if (candidate->date > toDate) break;
            if (candidate->date >= fromDate) matches.push_back(candidate);
        }
        return matches;
    }

    std::vector<int> getChainLengths() const {
        std::vector<int> lengths;
        for (int index = 0; index < TABLE_SIZE; index++) {
            int length = 0;
            for (EventNode* node = buckets[index]; node != nullptr; node = node->next) {
                length++;
            }
            lengths.push_back(length);
        }
        return lengths;
    }

    std::vector<std::string> getBucketChain(int bucketIndex) const {
        std::vector<std::string> chain;
        if (bucketIndex < 0 || bucketIndex >= TABLE_SIZE) return chain;
        for (EventNode* node = buckets[bucketIndex]; node != nullptr; node = node->next) {
            chain.push_back("#" + std::to_string(node->event->id) + " " + node->event->name);
        }
        return chain;
    }

    int getMaxId() const {
        int maxId = 0;
        std::vector<Event*> allEvents = getAllEvents();
        for (Event* current : allEvents) {
            if (current->id > maxId) maxId = current->id;
        }
        return maxId;
    }

    int size() const { return eventCount; }

    bool isEmpty() const { return eventCount == 0; }

    int getTableSize() const { return TABLE_SIZE; }

    double loadFactor() const {
        return static_cast<double>(eventCount) / TABLE_SIZE;
    }

    void clear() {
        for (int index = 0; index < TABLE_SIZE; index++) {
            EventNode* current = buckets[index];
            while (current != nullptr) {
                EventNode* nextNode = current->next;
                delete current;
                current = nextNode;
            }
            buckets[index] = nullptr;
        }
        eventCount = 0;
    }
};

#endif
