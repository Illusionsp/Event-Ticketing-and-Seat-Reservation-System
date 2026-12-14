#ifndef SORTING_H
#define SORTING_H

#include <vector>
#include <string>
#include <utility>
#include "EventHashTable.h"

enum class EventSortKey { Price, Date, Name, TicketsSold };

class Sorting {
public:
    Sorting() {}

    ~Sorting() {}

    static void bubbleSort(std::vector<int>& data) {
        int size = static_cast<int>(data.size());
        for (int pass = 0; pass < size - 1; pass++) {
            bool swapped = false;
            for (int index = 0; index < size - 1 - pass; index++) {
                if (data[index] > data[index + 1]) {
                    std::swap(data[index], data[index + 1]);
                    swapped = true;
                }
            }
            if (!swapped) break;
        }
    }

    static void insertionSort(std::vector<int>& data) {
        for (size_t index = 1; index < data.size(); index++) {
            int key = data[index];
            int position = static_cast<int>(index) - 1;
            while (position >= 0 && data[position] > key) {
                data[position + 1] = data[position];
                position--;
            }
            data[position + 1] = key;
        }
    }

    static void mergeSort(std::vector<int>& data) {
        if (data.size() < 2) return;
        std::vector<int> buffer(data.size());
        mergeSortHelper(data, buffer, 0, static_cast<int>(data.size()) - 1);
    }

    static void quickSort(std::vector<int>& data) {
        if (data.size() < 2) return;
        quickSortHelper(data, 0, static_cast<int>(data.size()) - 1);
    }

    static void heapSort(std::vector<int>& data) {
        int size = static_cast<int>(data.size());
        for (int index = size / 2 - 1; index >= 0; index--) {
            siftDown(data, size, index);
        }
        for (int end = size - 1; end > 0; end--) {
            std::swap(data[0], data[end]);
            siftDown(data, end, 0);
        }
    }

    static bool isSorted(const std::vector<int>& data) {
        for (size_t index = 1; index < data.size(); index++) {
            if (data[index - 1] > data[index]) return false;
        }
        return true;
    }

    static int linearSearch(const std::vector<int>& data, int target, int& comparisons) {
        comparisons = 0;
        for (size_t index = 0; index < data.size(); index++) {
            comparisons++;
            if (data[index] == target) return static_cast<int>(index);
        }
        return -1;
    }

    static int binarySearch(const std::vector<int>& data, int target, int& comparisons) {
        comparisons = 0;
        int low = 0;
        int high = static_cast<int>(data.size()) - 1;
        while (low <= high) {
            int middle = low + (high - low) / 2;
            comparisons++;
            if (data[middle] == target) return middle;
            if (data[middle] < target) low = middle + 1;
            else high = middle - 1;
        }
        return -1;
    }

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
            if (!eventComesBefore(events[rightIndex], events[leftIndex], key)) buffer[outputIndex++] = events[leftIndex++];
            else buffer[outputIndex++] = events[rightIndex++];
        }
        while (leftIndex <= middle) buffer[outputIndex++] = events[leftIndex++];
        while (rightIndex <= right) buffer[outputIndex++] = events[rightIndex++];
        for (int index = left; index <= right; index++) events[index] = buffer[index];
    }

    static void mergeSortHelper(std::vector<int>& data, std::vector<int>& buffer, int left, int right) {
        if (left >= right) return;
        int middle = left + (right - left) / 2;
        mergeSortHelper(data, buffer, left, middle);
        mergeSortHelper(data, buffer, middle + 1, right);
        merge(data, buffer, left, middle, right);
    }

    static void merge(std::vector<int>& data, std::vector<int>& buffer, int left, int middle, int right) {
        int leftIndex = left;
        int rightIndex = middle + 1;
        int outputIndex = left;
        while (leftIndex <= middle && rightIndex <= right) {
            if (data[leftIndex] <= data[rightIndex]) buffer[outputIndex++] = data[leftIndex++];
            else buffer[outputIndex++] = data[rightIndex++];
        }
        while (leftIndex <= middle) buffer[outputIndex++] = data[leftIndex++];
        while (rightIndex <= right) buffer[outputIndex++] = data[rightIndex++];
        for (int index = left; index <= right; index++) data[index] = buffer[index];
    }

    static void quickSortHelper(std::vector<int>& data, int low, int high) {
        if (low >= high) return;
        int pivotIndex = partition(data, low, high);
        quickSortHelper(data, low, pivotIndex - 1);
        quickSortHelper(data, pivotIndex + 1, high);
    }

    static int partition(std::vector<int>& data, int low, int high) {
        int middle = low + (high - low) / 2;
        std::swap(data[middle], data[high]);
        int pivot = data[high];
        int boundary = low;
        for (int index = low; index < high; index++) {
            if (data[index] < pivot) {
                std::swap(data[index], data[boundary]);
                boundary++;
            }
        }
        std::swap(data[boundary], data[high]);
        return boundary;
    }

    static void siftDown(std::vector<int>& data, int heapSize, int rootIndex) {
        while (true) {
            int largest = rootIndex;
            int leftChild = 2 * rootIndex + 1;
            int rightChild = 2 * rootIndex + 2;
            if (leftChild < heapSize && data[leftChild] > data[largest]) largest = leftChild;
            if (rightChild < heapSize && data[rightChild] > data[largest]) largest = rightChild;
            if (largest == rootIndex) return;
            std::swap(data[rootIndex], data[largest]);
            rootIndex = largest;
        }
    }
};

#endif
