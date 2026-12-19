
// Divide the list into two halves, sort each half, then merge them.
// Equal prices keep their original order (stable).

#ifndef EVENTPRO_MERGE_SORT_H
#define EVENTPRO_MERGE_SORT_H

#include <vector>
#include "EventHashTable.h"

using namespace std;

void mergeSortByPrice(vector<Event*>& list, int left, int right) {
    if (left >= right) return;

    int middle = left + (right - left) / 2;
    mergeSortByPrice(list, left, middle);
    mergeSortByPrice(list, middle + 1, right);

    vector<Event*> buffer(right - left + 1);
    int i = left;
    int j = middle + 1;
    int k = 0;

    while (i <= middle && j <= right) {
        if (list[j]->price < list[i]->price) {
            buffer[k] = list[j];
            j++;
        } else {
            buffer[k] = list[i];
            i++;
        }
        k++;
    }
    while (i <= middle) {
        buffer[k] = list[i];
        i++;
        k++;
    }
    while (j <= right) {
        buffer[k] = list[j];
        j++;
        k++;
    }
    for (int x = 0; x < k; x++) {
        list[left + x] = buffer[x];
    }
}

#endif
