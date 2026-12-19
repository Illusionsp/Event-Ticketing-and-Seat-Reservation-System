
// Each node is one seat. Seats are stored in a balanced BST, so finding,
// booking and releasing a seat are simple tree walks.

#ifndef EVENTPRO_SEAT_TREE_H
#define EVENTPRO_SEAT_TREE_H

#include <string>
#include <utility>
#include <vector>

using namespace std;

struct SeatNode {
    int seat;
    bool isBooked = false;
    string bookedBy;
    SeatNode* left = nullptr;
    SeatNode* right = nullptr;

    explicit SeatNode(int number) : seat(number) {}
};

class SeatTree {
private:
    SeatNode* root = nullptr;
    int seatCount = 0;
    int availableCount = 0;

    // Build a balanced BST from the seat range low..high.
    SeatNode* build(int low, int high) {
        if (low > high) return nullptr;
        int mid = (low + high) / 2;
        SeatNode* node = new SeatNode(mid);
        node->left = build(low, mid - 1);
        node->right = build(mid + 1, high);
        return node;
    }

    void freeTree(SeatNode* node) {
        if (node == nullptr) return;
        freeTree(node->left);
        freeTree(node->right);
        delete node;
    }

    SeatNode* findNode(SeatNode* node, int seat) const {
        while (node != nullptr) {
            if (seat == node->seat) return node;
            if (seat < node->seat) node = node->left;
            else node = node->right;
        }
        return nullptr;
    }

    // In-order traversal: visits seats from smallest to largest.
    void collect(SeatNode* node, vector<SeatNode*>& result) const {
        if (node == nullptr) return;
        collect(node->left, result);
        result.push_back(node);
        collect(node->right, result);
    }

    vector<SeatNode*> allNodes() const {
        vector<SeatNode*> nodes;
        collect(root, nodes);
        return nodes;
    }

public:
    explicit SeatTree(int totalSeats = 0) {
        if (totalSeats > 0) {
            root = build(1, totalSeats);
            seatCount = totalSeats;
            availableCount = totalSeats;
        }
    }

    SeatTree(const SeatTree&) = delete;
    SeatTree& operator=(const SeatTree&) = delete;

    ~SeatTree() {
        freeTree(root);
    }

    bool bookSeat(int seat, const string& username) {
        SeatNode* node = findNode(root, seat);
        if (node == nullptr || node->isBooked) return false;
        node->isBooked = true;
        node->bookedBy = username;
        availableCount--;
        return true;
    }

    bool releaseSeat(int seat) {
        SeatNode* node = findNode(root, seat);
        if (node == nullptr || !node->isBooked) return false;
        node->isBooked = false;
        node->bookedBy = "";
        availableCount++;
        return true;
    }

    string getOwner(int seat) const {
        SeatNode* node = findNode(root, seat);
        if (node == nullptr) return "";
        return node->bookedBy;
    }

    int findFirstAvailable() const {
        for (SeatNode* node : allNodes()) {
            if (!node->isBooked) return node->seat;
        }
        return -1;
    }

    int countAvailable() const { return availableCount; }
    int countBooked() const { return seatCount - availableCount; }
    bool isSoldOut() const { return availableCount == 0; }

    vector<int> getAvailableSeats() const {
        vector<int> seats;
        for (SeatNode* node : allNodes()) {
            if (!node->isBooked) seats.push_back(node->seat);
        }
        return seats;
    }

    vector<pair<int, string>> getBookedSeats() const {
        vector<pair<int, string>> booked;
        for (SeatNode* node : allNodes()) {
            if (node->isBooked) booked.push_back(make_pair(node->seat, node->bookedBy));
        }
        return booked;
    }

    vector<int> getSeatsOwnedBy(const string& username) const {
        vector<int> owned;
        for (SeatNode* node : allNodes()) {
            if (node->isBooked && node->bookedBy == username) owned.push_back(node->seat);
        }
        return owned;
    }

    void releaseAll() {
        for (SeatNode* node : allNodes()) {
            node->isBooked = false;
            node->bookedBy = "";
        }
        availableCount = seatCount;
    }
};

#endif
