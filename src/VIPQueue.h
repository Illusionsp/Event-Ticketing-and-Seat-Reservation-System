#ifndef VIPQUEUE_H
#define VIPQUEUE_H

#include <string>
#include <vector>
#include <algorithm>
#include <utility>

struct VIPRequest {
    std::string username;
    int priority = 0;
    int joinOrder = 0;
};

class VIPQueue {
private:
    std::vector<VIPRequest> heap;
    int nextJoinOrder;

    static bool comesBefore(const VIPRequest& first, const VIPRequest& second) {
        if (first.priority != second.priority) return first.priority > second.priority;
        return first.joinOrder < second.joinOrder;
    }

    void siftUp(int index) {
        while (index > 0) {
            int parentIndex = (index - 1) / 2;
            if (!comesBefore(heap[index], heap[parentIndex])) break;
            std::swap(heap[index], heap[parentIndex]);
            index = parentIndex;
        }
    }

    void siftDown(int index) {
        int heapSize = static_cast<int>(heap.size());
        while (true) {
            int bestIndex = index;
            int leftChild = 2 * index + 1;
            int rightChild = 2 * index + 2;
            if (leftChild < heapSize && comesBefore(heap[leftChild], heap[bestIndex])) bestIndex = leftChild;
            if (rightChild < heapSize && comesBefore(heap[rightChild], heap[bestIndex])) bestIndex = rightChild;
            if (bestIndex == index) break;
            std::swap(heap[index], heap[bestIndex]);
            index = bestIndex;
        }
    }

public:
    VIPQueue() : nextJoinOrder(0) {}

    ~VIPQueue() {
        clear();
    }

    bool push(const std::string& username, int priority) {
        if (username.empty() || contains(username)) return false;
        VIPRequest request;
        request.username = username;
        request.priority = priority;
        request.joinOrder = nextJoinOrder++;
        heap.push_back(request);
        siftUp(static_cast<int>(heap.size()) - 1);
        return true;
    }

    VIPRequest pop() {
        if (heap.empty()) return VIPRequest();
        VIPRequest top = heap[0];
        heap[0] = heap.back();
        heap.pop_back();
        if (!heap.empty()) siftDown(0);
        return top;
    }

    VIPRequest peek() const {
        if (heap.empty()) return VIPRequest();
        return heap[0];
    }

    bool isEmpty() const { return heap.empty(); }

    int size() const { return static_cast<int>(heap.size()); }

    bool contains(const std::string& username) const {
        for (const VIPRequest& request : heap) {
            if (request.username == username) return true;
        }
        return false;
    }

    std::vector<VIPRequest> toVector() const {
        std::vector<VIPRequest> ordered = heap;
        std::sort(ordered.begin(), ordered.end(), comesBefore);
        return ordered;
    }

    bool removeUser(const std::string& username) {
        if (!contains(username)) return false;
        std::vector<VIPRequest> remaining;
        for (const VIPRequest& request : heap) {
            if (request.username != username) remaining.push_back(request);
        }
        heap.clear();
        for (const VIPRequest& request : remaining) {
            heap.push_back(request);
            siftUp(static_cast<int>(heap.size()) - 1);
        }
        return true;
    }

    void clear() {
        heap.clear();
        nextJoinOrder = 0;
    }
};

#endif
