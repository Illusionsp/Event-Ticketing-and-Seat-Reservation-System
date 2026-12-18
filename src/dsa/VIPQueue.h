#ifndef VIPQUEUE_H
#define VIPQUEUE_H

#include <string>
#include <vector>

struct VIPRequest {
    std::string username;
    int priority;
    int joinOrder;
};

class VIPQueue {
private:
    std::vector<VIPRequest> heap;
    int nextJoinOrder;

    bool comesBefore(VIPRequest a, VIPRequest b) const {
        if (a.priority != b.priority) return a.priority > b.priority; // higher priority first
        return a.joinOrder < b.joinOrder; // earlier first
    }

    void swapReq(int i, int j) {
        VIPRequest temp = heap[i];
        heap[i] = heap[j];
        heap[j] = temp;
    }

    void siftUp(int index) {
        while (index > 0) {
            int parent = (index - 1) / 2;
            if (!comesBefore(heap[index], heap[parent])) break;
            swapReq(index, parent);
            index = parent;
        }
    }

    void siftDown(int index) {
        int size = (int)heap.size();
        while (true) {
            int best = index;
            int left = 2 * index + 1;
            int right = 2 * index + 2;

            if (left < size && comesBefore(heap[left], heap[best])) best = left;
            if (right < size && comesBefore(heap[right], heap[best])) best = right;
            if (best == index) break;

            swapReq(index, best);
            index = best;
        }
    }

public:
    VIPQueue() {
        nextJoinOrder = 0;
    }

    bool isEmpty() const {
        return heap.empty();
    }

    int size() const {
        return (int)heap.size();
    }

    bool contains(std::string username) const {
        for (int i = 0; i < (int)heap.size(); i++) {
            if (heap[i].username == username) return true;
        }
        return false;
    }

    bool push(std::string username, int priority) {
        if (username == "" || contains(username)) return false;

        VIPRequest req;
        req.username = username;
        req.priority = priority;
        req.joinOrder = nextJoinOrder;
        nextJoinOrder++;

        heap.push_back(req);
        siftUp((int)heap.size() - 1);
        return true;
    }

    VIPRequest pop() {
        VIPRequest emptyReq;
        emptyReq.username = "";
        emptyReq.priority = 0;
        emptyReq.joinOrder = 0;
        if (heap.empty()) return emptyReq;

        VIPRequest topReq = heap[0];
        heap[0] = heap[heap.size() - 1];
        heap.pop_back();
        if (!heap.empty()) siftDown(0);
        return topReq;
    }

    VIPRequest peek() const {
        VIPRequest emptyReq;
        emptyReq.username = "";
        emptyReq.priority = 0;
        emptyReq.joinOrder = 0;
        if (heap.empty()) return emptyReq;
        return heap[0];
    }

    bool removeUser(std::string username) {
        if (!contains(username)) return false;

        std::vector<VIPRequest> remaining;
        for (int i = 0; i < (int)heap.size(); i++) {
            if (heap[i].username != username) remaining.push_back(heap[i]);
        }

        heap.clear();
        for (int i = 0; i < (int)remaining.size(); i++) {
            heap.push_back(remaining[i]);
            siftUp((int)heap.size() - 1);
        }
        return true;
    }

    std::vector<VIPRequest> toVector() const {
        // copy heap and sort by priority (simple selection sort)
        std::vector<VIPRequest> ordered = heap;
        for (int i = 0; i < (int)ordered.size(); i++) {
            int best = i;
            for (int j = i + 1; j < (int)ordered.size(); j++) {
                if (comesBefore(ordered[j], ordered[best])) best = j;
            }
            if (best != i) {
                VIPRequest temp = ordered[i];
                ordered[i] = ordered[best];
                ordered[best] = temp;
            }
        }
        return ordered;
    }

    void clear() {
        heap.clear();
        nextJoinOrder = 0;
    }
};

#endif
