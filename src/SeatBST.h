#ifndef SEATBST_H
#define SEATBST_H

#include <string>
#include <vector>
#include <utility>

struct SeatNode {
    int seatNumber;
    bool isBooked;
    std::string bookedBy;
    SeatNode* left;
    SeatNode* right;
};

class SeatBST {
private:
    SeatNode* root;
    int seatCount;

    SeatNode* makeNode(int number) {
        SeatNode* newNode = new SeatNode;
        newNode->seatNumber = number;
        newNode->isBooked = false;
        newNode->bookedBy = "";
        newNode->left = NULL;
        newNode->right = NULL;
        return newNode;
    }

    SeatNode* buildBalanced(int low, int high) {
        if (low > high) return NULL;
        int middle = low + (high - low) / 2;

        SeatNode* node = makeNode(middle);
        node->left = buildBalanced(low, middle - 1);
        node->right = buildBalanced(middle + 1, high);
        return node;
    }

    SeatNode* insertHelper(SeatNode* node, int seatNumber, bool& inserted) {
        if (node == NULL) {
            inserted = true;
            return makeNode(seatNumber);
        }

        if (seatNumber < node->seatNumber) {
            node->left = insertHelper(node->left, seatNumber, inserted);
        } else if (seatNumber > node->seatNumber) {
            node->right = insertHelper(node->right, seatNumber, inserted);
        }
        return node;
    }

    void destroy(SeatNode* node) {
        if (node == NULL) return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

    void collectInOrder(SeatNode* node, std::vector<SeatNode*>& output) const {
        if (node == NULL) return;
        collectInOrder(node->left, output);
        output.push_back(node);
        collectInOrder(node->right, output);
    }

    void collectPreOrder(SeatNode* node, std::vector<int>& output) const {
        if (node == NULL) return;
        output.push_back(node->seatNumber);
        collectPreOrder(node->left, output);
        collectPreOrder(node->right, output);
    }

    void collectPostOrder(SeatNode* node, std::vector<int>& output) const {
        if (node == NULL) return;
        collectPostOrder(node->left, output);
        collectPostOrder(node->right, output);
        output.push_back(node->seatNumber);
    }

    int heightHelper(SeatNode* node) const {
        if (node == NULL) return 0;
        int leftHeight = heightHelper(node->left);
        int rightHeight = heightHelper(node->right);
        if (leftHeight > rightHeight) return 1 + leftHeight;
        return 1 + rightHeight;
    }

    void drawHelper(SeatNode* node, int depth, std::vector<std::string>& lines) const {
        if (node == NULL) return;
        drawHelper(node->right, depth + 1, lines);

        std::string label = std::to_string(node->seatNumber);
        if (node->isBooked) label = label + "*";
        std::string space = "";
        for (int i = 0; i < depth * 6; i++) space = space + " ";
        lines.push_back(space + "[" + label + "]");

        drawHelper(node->left, depth + 1, lines);
    }

    std::vector<SeatNode*> getAllNodes() const {
        std::vector<SeatNode*> nodes;
        collectInOrder(root, nodes);
        return nodes;
    }

public:
    SeatBST() {
        root = NULL;
        seatCount = 0;
    }

    SeatBST(int totalSeats) {
        root = NULL;
        seatCount = 0;
        buildSeats(totalSeats);
    }

    ~SeatBST() {
        destroy(root);
    }

    void buildSeats(int totalSeats) {
        destroy(root);
        root = NULL;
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
        while (current != NULL) {
            if (seatNumber == current->seatNumber) return current;
            if (seatNumber < current->seatNumber) current = current->left;
            else current = current->right;
        }
        return NULL;
    }

    bool seatExists(int seatNumber) const {
        if (find(seatNumber) == NULL) return false;
        return true;
    }

    bool isAvailable(int seatNumber) const {
        SeatNode* seat = find(seatNumber);
        if (seat == NULL) return false;
        if (seat->isBooked) return false;
        return true;
    }

    bool bookSeat(int seatNumber, std::string username) {
        SeatNode* seat = find(seatNumber);
        if (seat == NULL) return false;
        if (seat->isBooked) return false;
        seat->isBooked = true;
        seat->bookedBy = username;
        return true;
    }

    bool releaseSeat(int seatNumber) {
        SeatNode* seat = find(seatNumber);
        if (seat == NULL) return false;
        if (!seat->isBooked) return false;
        seat->isBooked = false;
        seat->bookedBy = "";
        return true;
    }

    std::string getOwner(int seatNumber) const {
        SeatNode* seat = find(seatNumber);
        if (seat == NULL) return "";
        return seat->bookedBy;
    }

    bool bookMultiple(std::vector<int> seatNumbers, std::string username) {
        if (seatNumbers.empty()) return false;

        // copy and sort (simple sort)
        std::vector<int> sortedSeats = seatNumbers;
        for (int i = 0; i < (int)sortedSeats.size(); i++) {
            for (int j = i + 1; j < (int)sortedSeats.size(); j++) {
                if (sortedSeats[j] < sortedSeats[i]) {
                    int temp = sortedSeats[i];
                    sortedSeats[i] = sortedSeats[j];
                    sortedSeats[j] = temp;
                }
            }
        }

        // check duplicates and availability
        for (int i = 0; i < (int)sortedSeats.size(); i++) {
            if (i > 0 && sortedSeats[i] == sortedSeats[i - 1]) return false;
            if (!isAvailable(sortedSeats[i])) return false;
        }

        // book all
        for (int i = 0; i < (int)sortedSeats.size(); i++) {
            bookSeat(sortedSeats[i], username);
        }
        return true;
    }

    int findFirstAvailable() const {
        std::vector<SeatNode*> nodes = getAllNodes();
        for (int i = 0; i < (int)nodes.size(); i++) {
            if (!nodes[i]->isBooked) return nodes[i]->seatNumber;
        }
        return -1;
    }

    int countAvailable() const {
        int freeSeats = 0;
        std::vector<SeatNode*> nodes = getAllNodes();
        for (int i = 0; i < (int)nodes.size(); i++) {
            if (!nodes[i]->isBooked) freeSeats++;
        }
        return freeSeats;
    }

    int countBooked() const {
        return seatCount - countAvailable();
    }

    bool isSoldOut() const {
        if (countAvailable() == 0) return true;
        return false;
    }

    std::vector<int> getAvailableSeats() const {
        std::vector<int> freeSeats;
        std::vector<SeatNode*> nodes = getAllNodes();
        for (int i = 0; i < (int)nodes.size(); i++) {
            if (!nodes[i]->isBooked) freeSeats.push_back(nodes[i]->seatNumber);
        }
        return freeSeats;
    }

    std::vector<std::pair<int, std::string> > getBookedSeats() const {
        std::vector<std::pair<int, std::string> > booked;
        std::vector<SeatNode*> nodes = getAllNodes();
        for (int i = 0; i < (int)nodes.size(); i++) {
            if (nodes[i]->isBooked) {
                booked.push_back(std::make_pair(nodes[i]->seatNumber, nodes[i]->bookedBy));
            }
        }
        return booked;
    }

    std::vector<int> getSeatsOwnedBy(std::string username) const {
        std::vector<int> owned;
        std::vector<SeatNode*> nodes = getAllNodes();
        for (int i = 0; i < (int)nodes.size(); i++) {
            if (nodes[i]->isBooked && nodes[i]->bookedBy == username) {
                owned.push_back(nodes[i]->seatNumber);
            }
        }
        return owned;
    }

    void releaseAll() {
        std::vector<SeatNode*> nodes = getAllNodes();
        for (int i = 0; i < (int)nodes.size(); i++) {
            nodes[i]->isBooked = false;
            nodes[i]->bookedBy = "";
        }
    }

    int getSeatCount() const { return seatCount; }
    int height() const { return heightHelper(root); }
    int getRootSeat() const {
        if (root == NULL) return -1;
        return root->seatNumber;
    }

    std::vector<int> preOrder() const {
        std::vector<int> order;
        collectPreOrder(root, order);
        return order;
    }

    std::vector<int> inOrder() const {
        std::vector<int> order;
        std::vector<SeatNode*> nodes = getAllNodes();
        for (int i = 0; i < (int)nodes.size(); i++) {
            order.push_back(nodes[i]->seatNumber);
        }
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
