#ifndef SEATBST_H
#define SEATBST_H

#include <string>
#include <vector>
#include <utility>
#include <algorithm>

struct SeatNode {
    int seatNumber;
    bool isBooked;
    std::string bookedBy;
    SeatNode* left;
    SeatNode* right;

    explicit SeatNode(int number)
        : seatNumber(number), isBooked(false), bookedBy(""),
          left(nullptr), right(nullptr) {}
};

class SeatBST {
private:
    SeatNode* root;
    int seatCount;

    SeatNode* buildBalanced(int low, int high) {
        if (low > high) return nullptr;
        int middle = low + (high - low) / 2;
        SeatNode* node = new SeatNode(middle);
        node->left = buildBalanced(low, middle - 1);
        node->right = buildBalanced(middle + 1, high);
        return node;
    }

    SeatNode* insertHelper(SeatNode* node, int seatNumber, bool& inserted) {
        if (node == nullptr) {
            inserted = true;
            return new SeatNode(seatNumber);
        }
        if (seatNumber < node->seatNumber) {
            node->left = insertHelper(node->left, seatNumber, inserted);
        } else if (seatNumber > node->seatNumber) {
            node->right = insertHelper(node->right, seatNumber, inserted);
        }
        return node;
    }

    void destroy(SeatNode* node) {
        if (node == nullptr) return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

    void collectInOrder(SeatNode* node, std::vector<SeatNode*>& output) const {
        if (node == nullptr) return;
        collectInOrder(node->left, output);
        output.push_back(node);
        collectInOrder(node->right, output);
    }

    int heightHelper(SeatNode* node) const {
        if (node == nullptr) return 0;
        int leftHeight = heightHelper(node->left);
        int rightHeight = heightHelper(node->right);
        return 1 + std::max(leftHeight, rightHeight);
    }

    void collectPreOrder(SeatNode* node, std::vector<int>& output) const {
        if (node == nullptr) return;
        output.push_back(node->seatNumber);
        collectPreOrder(node->left, output);
        collectPreOrder(node->right, output);
    }

    void collectPostOrder(SeatNode* node, std::vector<int>& output) const {
        if (node == nullptr) return;
        collectPostOrder(node->left, output);
        collectPostOrder(node->right, output);
        output.push_back(node->seatNumber);
    }

    void drawHelper(SeatNode* node, int depth, std::vector<std::string>& lines) const {
        if (node == nullptr) return;
        drawHelper(node->right, depth + 1, lines);
        std::string label = std::to_string(node->seatNumber) + (node->isBooked ? "*" : "");
        lines.push_back(std::string(depth * 6, ' ') + "[" + label + "]");
        drawHelper(node->left, depth + 1, lines);
    }

    std::vector<SeatNode*> getAllNodes() const {
        std::vector<SeatNode*> nodes;
        collectInOrder(root, nodes);
        return nodes;
    }

public:
    SeatBST() : root(nullptr), seatCount(0) {}

    explicit SeatBST(int totalSeats) : root(nullptr), seatCount(0) {
        buildSeats(totalSeats);
    }

    ~SeatBST() {
        destroy(root);
    }

    SeatBST(const SeatBST&) = delete;
    SeatBST& operator=(const SeatBST&) = delete;

    void buildSeats(int totalSeats) {
        destroy(root);
        root = nullptr;
        seatCount = 0;
        if (totalSeats <= 0) return;
        root = buildBalanced(1, totalSeats);
        seatCount = totalSeats;
    }

    bool insertSeat(int seatNumber) {
        if (seatNumber <= 0) return false;
        bool inserted = false;
        root = insertHelper(root, seatNumber, inserted);
        if (inserted) seatCount++;
        return inserted;
    }

    SeatNode* find(int seatNumber) const {
        SeatNode* current = root;
        while (current != nullptr) {
            if (seatNumber == current->seatNumber) return current;
            if (seatNumber < current->seatNumber) current = current->left;
            else current = current->right;
        }
        return nullptr;
    }

    bool seatExists(int seatNumber) const {
        return find(seatNumber) != nullptr;
    }

    bool isAvailable(int seatNumber) const {
        SeatNode* seat = find(seatNumber);
        return seat != nullptr && !seat->isBooked;
    }

    bool bookSeat(int seatNumber, const std::string& username) {
        SeatNode* seat = find(seatNumber);
        if (seat == nullptr || seat->isBooked) return false;
        seat->isBooked = true;
        seat->bookedBy = username;
        return true;
    }

    bool releaseSeat(int seatNumber) {
        SeatNode* seat = find(seatNumber);
        if (seat == nullptr || !seat->isBooked) return false;
        seat->isBooked = false;
        seat->bookedBy = "";
        return true;
    }

    std::string getOwner(int seatNumber) const {
        SeatNode* seat = find(seatNumber);
        if (seat == nullptr) return "";
        return seat->bookedBy;
    }

    bool bookMultiple(const std::vector<int>& seatNumbers, const std::string& username) {
        if (seatNumbers.empty()) return false;
        std::vector<int> sortedSeats = seatNumbers;
        std::sort(sortedSeats.begin(), sortedSeats.end());
        for (size_t index = 0; index < sortedSeats.size(); index++) {
            if (index > 0 && sortedSeats[index] == sortedSeats[index - 1]) return false;
            if (!isAvailable(sortedSeats[index])) return false;
        }
        for (int seatNumber : sortedSeats) {
            bookSeat(seatNumber, username);
        }
        return true;
    }

    int findFirstAvailable() const {
        std::vector<SeatNode*> nodes = getAllNodes();
        for (SeatNode* seat : nodes) {
            if (!seat->isBooked) return seat->seatNumber;
        }
        return -1;
    }

    int countAvailable() const {
        int freeSeats = 0;
        std::vector<SeatNode*> nodes = getAllNodes();
        for (SeatNode* seat : nodes) {
            if (!seat->isBooked) freeSeats++;
        }
        return freeSeats;
    }

    int countBooked() const {
        return seatCount - countAvailable();
    }

    bool isSoldOut() const {
        return countAvailable() == 0;
    }

    std::vector<int> getAvailableSeats() const {
        std::vector<int> freeSeats;
        std::vector<SeatNode*> nodes = getAllNodes();
        for (SeatNode* seat : nodes) {
            if (!seat->isBooked) freeSeats.push_back(seat->seatNumber);
        }
        return freeSeats;
    }

    std::vector<std::pair<int, std::string>> getBookedSeats() const {
        std::vector<std::pair<int, std::string>> booked;
        std::vector<SeatNode*> nodes = getAllNodes();
        for (SeatNode* seat : nodes) {
            if (seat->isBooked) booked.push_back({seat->seatNumber, seat->bookedBy});
        }
        return booked;
    }

    std::vector<int> getSeatsOwnedBy(const std::string& username) const {
        std::vector<int> owned;
        std::vector<SeatNode*> nodes = getAllNodes();
        for (SeatNode* seat : nodes) {
            if (seat->isBooked && seat->bookedBy == username) owned.push_back(seat->seatNumber);
        }
        return owned;
    }

    void releaseAll() {
        std::vector<SeatNode*> nodes = getAllNodes();
        for (SeatNode* seat : nodes) {
            seat->isBooked = false;
            seat->bookedBy = "";
        }
    }

    int getSeatCount() const { return seatCount; }

    int height() const { return heightHelper(root); }

    int getRootSeat() const { return root == nullptr ? -1 : root->seatNumber; }

    std::vector<int> preOrder() const {
        std::vector<int> order;
        collectPreOrder(root, order);
        return order;
    }

    std::vector<int> inOrder() const {
        std::vector<int> order;
        std::vector<SeatNode*> nodes = getAllNodes();
        for (SeatNode* seat : nodes) order.push_back(seat->seatNumber);
        return order;
    }

    std::vector<int> postOrder() const {
        std::vector<int> order;
        collectPostOrder(root, order);
        return order;
    }

    std::vector<std::string> drawSideways() const {
        std::vector<std::string> lines;
        drawHelper(root, 0, lines);
        return lines;
    }
};

#endif
