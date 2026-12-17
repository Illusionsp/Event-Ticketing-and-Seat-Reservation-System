#ifndef SORTING_H
#define SORTING_H

#include <vector>
#include "EventHashTable.h"

enum class EventSortKey { Price, Date, Name, TicketsSold };

class Sorting {
public:
    static void mergeSortEvents(std::vector<Event*>& events, EventSortKey key) {
        if (events.size() < 2) return;
        std::vector<Event*> buffer(events.size());
        mergeSortEventsHelper(events, buffer, 0, static_cast<int>(events.size()) - 1, key);
    }

private:
    static bool eventComesBefore(const Event* first, const Event* second, EventSortKey key) {
        switch (key) {
            case EventSortKey::Price:       return first->price < second->price;
            case EventSortKey::Date:        return first->date < second->date;
            case EventSortKey::Name:        return first->name < second->name;
            case EventSortKey::TicketsSold: return first->ticketsSold > second->ticketsSold;
        }
        return false;
    }

    static void mergeSortEventsHelper(std::vector<Event*>& events, std::vector<Event*>& buffer,
                                      int left, int right, EventSortKey key) {
        if (left >= right) return;
        int middle = left + (right - left) / 2;
        mergeSortEventsHelper(events, buffer, left, middle, key);
        mergeSortEventsHelper(events, buffer, middle + 1, right, key);
        mergeEvents(events, buffer, left, middle, right, key);
    }

    static void mergeEvents(std::vector<Event*>& events, std::vector<Event*>& buffer,
                            int left, int middle, int right, EventSortKey key) {
        int leftIndex = left;
        int rightIndex = middle + 1;
        int outputIndex = left;
        while (leftIndex <= middle && rightIndex <= right) {
            // <= style keeps the sort stable (equal keys keep original order)
            if (!eventComesBefore(events[rightIndex], events[leftIndex], key)) {
                buffer[outputIndex++] = events[leftIndex++];
            } else {
                buffer[outputIndex++] = events[rightIndex++];
            }
        }
        while (leftIndex <= middle) buffer[outputIndex++] = events[leftIndex++];
        while (rightIndex <= right) buffer[outputIndex++] = events[rightIndex++];
        for (int index = left; index <= right; index++) events[index] = buffer[index];
    }
};

#endif
