#ifndef EVENTHASHTABLE_H
#define EVENTHASHTABLE_H

#include <string>
#include <vector>
#include "SeatBST.h"
#include "WaitlistQueue.h"
#include "VIPQueue.h"

struct Event {
    int id;
    std::string name;
    std::string venue;
    std::string category;
    std::string date;
    double price;
    int totalSeats;
    int ticketsSold;
    double revenue;
    bool isCancelled;
    SeatBST* seats;
    WaitlistQueue* waitlist;
    VIPQueue* vipQueue;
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

public:
    EventHashTable() {
        eventCount = 0;
        for (int i = 0; i < TABLE_SIZE; i++) {
            buckets[i] = NULL;
        }
    }

    ~EventHashTable() {
        clear();
    }

    int size() const { return eventCount; }
    bool isEmpty() const { return eventCount == 0; }

    void clear() {
        for (int i = 0; i < TABLE_SIZE; i++) {
            EventNode* current = buckets[i];
            while (current != NULL) {
                EventNode* nextNode = current->next;
                delete current;
                current = nextNode;
            }
            buckets[i] = NULL;
        }
        eventCount = 0;
    }

    bool insert(Event* newEvent) {
        if (newEvent == NULL) return false;
        if (find(newEvent->id) != NULL) return false;

        int index = hashFunction(newEvent->id);
        EventNode* newNode = new EventNode;
        newNode->event = newEvent;
        newNode->next = buckets[index];
        buckets[index] = newNode;
        eventCount++;
        return true;
    }

    Event* find(int eventId) const {
        int index = hashFunction(eventId);
        EventNode* temp = buckets[index];
        while (temp != NULL) {
            if (temp->event->id == eventId) return temp->event;
            temp = temp->next;
        }
        return NULL;
    }

    bool remove(int eventId) {
        int index = hashFunction(eventId);
        EventNode* current = buckets[index];
        EventNode* previous = NULL;

        while (current != NULL) {
            if (current->event->id == eventId) {
                if (previous == NULL) buckets[index] = current->next;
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
        for (int i = 0; i < TABLE_SIZE; i++) {
            EventNode* temp = buckets[i];
            while (temp != NULL) {
                allEvents.push_back(temp->event);
                temp = temp->next;
            }
        }

        // simple sort by id (selection sort)
        for (int i = 0; i < (int)allEvents.size(); i++) {
            int minIndex = i;
            for (int j = i + 1; j < (int)allEvents.size(); j++) {
                if (allEvents[j]->id < allEvents[minIndex]->id) minIndex = j;
            }
            if (minIndex != i) {
                Event* temp = allEvents[i];
                allEvents[i] = allEvents[minIndex];
                allEvents[minIndex] = temp;
            }
        }
        return allEvents;
    }

    std::vector<int> getChainLengths() const {
        std::vector<int> lengths;
        for (int i = 0; i < TABLE_SIZE; i++) {
            int len = 0;
            EventNode* temp = buckets[i];
            while (temp != NULL) {
                len++;
                temp = temp->next;
            }
            lengths.push_back(len);
        }
        return lengths;
    }

    int getMaxId() const {
        int maxId = 0;
        std::vector<Event*> allEvents = getAllEvents();
        for (int i = 0; i < (int)allEvents.size(); i++) {
            if (allEvents[i]->id > maxId) maxId = allEvents[i]->id;
        }
        return maxId;
    }
};

#endif
