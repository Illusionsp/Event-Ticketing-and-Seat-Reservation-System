

#ifndef EVENTPRO_EVENT_HASH_TABLE_H
#define EVENTPRO_EVENT_HASH_TABLE_H

#include <list>
#include <string>
#include <vector>
#include "SeatTree.h"
#include "WaitlistQueue.h"

using namespace std;

struct Event {
    int id;
    string name;
    string venue;
    string category;
    string date;
    double price;
    int totalSeats;
    bool isCancelled = false;
    SeatTree seats;            // 2. BST of seats
    WaitlistQueue waitlist;    // 3. FIFO waitlist

    Event(int eventId, const string& eventName, const string& eventVenue,
          const string& eventCategory, const string& eventDate,
          double ticketPrice, int seatTotal)
        : id(eventId),
          name(eventName),
          venue(eventVenue),
          category(eventCategory),
          date(eventDate),
          price(ticketPrice),
          totalSeats(seatTotal),
          seats(seatTotal) {}
};

class EventTable {
private:
    static const int BUCKETS = 11;
    list<Event> buckets[BUCKETS];

    int hashId(int id) const {
        if (id < 0) id = -id;
        return id % BUCKETS;
    }

public:
    Event* addEvent(int id, const string& name, const string& venue,
                    const string& category, const string& date,
                    double price, int seatCount) {
        if (findEvent(id) != nullptr) return nullptr;
        int index = hashId(id);
        buckets[index].emplace_back(id, name, venue, category, date, price, seatCount);
        return &buckets[index].back();
    }

    Event* findEvent(int id) {
        int index = hashId(id);
        for (Event& event : buckets[index]) {
            if (event.id == id) return &event;
        }
        return nullptr;
    }

    int size() const {
        int total = 0;
        for (const list<Event>& bucket : buckets) {
            total += (int)bucket.size();
        }
        return total;
    }

    // Collect all events and sort them by ID with a simple selection sort.
    vector<Event*> getAllEvents() {
        vector<Event*> all;
        for (list<Event>& bucket : buckets) {
            for (Event& event : bucket) all.push_back(&event);
        }
        for (int i = 0; i < (int)all.size(); i++) {
            int minIndex = i;
            for (int j = i + 1; j < (int)all.size(); j++) {
                if (all[j]->id < all[minIndex]->id) minIndex = j;
            }
            if (minIndex != i) {
                Event* temp = all[i];
                all[i] = all[minIndex];
                all[minIndex] = temp;
            }
        }
        return all;
    }

    vector<int> getChainLengths() const {
        vector<int> lengths;
        for (int i = 0; i < BUCKETS; i++) {
            lengths.push_back((int)buckets[i].size());
        }
        return lengths;
    }

    int getMaxId() const {
        int maxId = 0;
        for (int i = 0; i < BUCKETS; i++) {
            for (const Event& event : buckets[i]) {
                if (event.id > maxId) maxId = event.id;
            }
        }
        return maxId;
    }
};

#endif
