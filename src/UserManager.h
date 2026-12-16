#ifndef USERMANAGER_H
#define USERMANAGER_H

#include <string>
#include <vector>
#include <algorithm>
#include <cctype>

struct User {
    std::string username;
    std::string password;
    bool isVIP = false;
    int ticketsBought = 0;
};

struct UserNode {
    User user;
    UserNode* next;
};

class UserManager {
private:
    static const int TABLE_SIZE = 13;
    UserNode* buckets[TABLE_SIZE];
    int userCount;

    int hashFunction(const std::string& username) const {
        unsigned int hashValue = 5381;
        for (char letter : username) {
            hashValue = hashValue * 33 + static_cast<unsigned char>(letter);
        }
        return static_cast<int>(hashValue % TABLE_SIZE);
    }

    static std::string hashPassword(const std::string& username, const std::string& password) {
        std::string salted = username + ":" + password;
        unsigned int hashValue = 5381;
        for (char letter : salted) {
            hashValue = hashValue * 33 + static_cast<unsigned char>(letter);
        }
        static const char* digits = "0123456789ABCDEF";
        std::string hex(8, '0');
        for (int position = 7; position >= 0; position--) {
            hex[position] = digits[hashValue % 16];
            hashValue /= 16;
        }
        return hex;
    }

    static bool compareByName(const User& first, const User& second) {
        return first.username < second.username;
    }

public:
    UserManager() : userCount(0) {
        for (int index = 0; index < TABLE_SIZE; index++) {
            buckets[index] = nullptr;
        }
    }

    ~UserManager() {
        clear();
    }

    UserManager(const UserManager&) = delete;
    UserManager& operator=(const UserManager&) = delete;

    static std::string makeCode(const std::string& text) {
        return hashPassword(text, "EventPro");
    }

    static std::string passwordHashFor(const std::string& username, const std::string& password) {
        return hashPassword(username, password);
    }

    static bool isValidUsername(const std::string& username) {
        if (username.size() < 3 || username.size() > 20) return false;
        for (char letter : username) {
            bool allowed = std::isalnum(static_cast<unsigned char>(letter)) || letter == '_';
            if (!allowed) return false;
        }
        return true;
    }

    static bool isValidPassword(const std::string& password) {
        if (password.size() < 4 || password.size() > 30) return false;
        for (char letter : password) {
            if (letter == ' ' || letter == '|') return false;
        }
        return true;
    }

    bool insertUser(const User& newUser) {
        if (!isValidUsername(newUser.username) || !isValidPassword(newUser.password)) return false;
        if (findUser(newUser.username) != nullptr) return false;
        int index = hashFunction(newUser.username);
        UserNode* newNode = new UserNode{newUser, buckets[index]};
        buckets[index] = newNode;
        userCount++;
        return true;
    }

    bool registerUser(const std::string& username, const std::string& password, bool isVIP) {
        if (!isValidPassword(password)) return false;
        User newUser;
        newUser.username = username;
        newUser.password = hashPassword(username, password);
        newUser.isVIP = isVIP;
        return insertUser(newUser);
    }

    User* findUser(const std::string& username) const {
        int index = hashFunction(username);
        for (UserNode* current = buckets[index]; current != nullptr; current = current->next) {
            if (current->user.username == username) return &current->user;
        }
        return nullptr;
    }

    User* login(const std::string& username, const std::string& password) const {
        User* found = findUser(username);
        if (found == nullptr || found->password != hashPassword(username, password)) return nullptr;
        return found;
    }

    std::vector<User> getAllUsers() const {
        std::vector<User> allUsers;
        for (int index = 0; index < TABLE_SIZE; index++) {
            for (UserNode* node = buckets[index]; node != nullptr; node = node->next) {
                allUsers.push_back(node->user);
            }
        }
        std::sort(allUsers.begin(), allUsers.end(), compareByName);
        return allUsers;
    }

    std::vector<std::string> getBucketChain(int bucketIndex) const {
        std::vector<std::string> chain;
        if (bucketIndex < 0 || bucketIndex >= TABLE_SIZE) return chain;
        for (UserNode* node = buckets[bucketIndex]; node != nullptr; node = node->next) {
            chain.push_back(node->user.username);
        }
        return chain;
    }

    int getTableSize() const { return TABLE_SIZE; }

    int size() const { return userCount; }

    double loadFactor() const {
        return static_cast<double>(userCount) / TABLE_SIZE;
    }

    void clear() {
        for (int index = 0; index < TABLE_SIZE; index++) {
            UserNode* current = buckets[index];
            while (current != nullptr) {
                UserNode* nextNode = current->next;
                delete current;
                current = nextNode;
            }
            buckets[index] = nullptr;
        }
        userCount = 0;
    }
};

#endif
