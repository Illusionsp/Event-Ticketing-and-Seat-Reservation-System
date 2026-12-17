#ifndef USERMANAGER_H
#define USERMANAGER_H

#include <string>
#include <vector>
#include <cctype>

struct User {
    std::string username;
    std::string password; // stored as hash
    bool isVIP;
    int ticketsBought;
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

    int hashFunction(std::string username) const {
        unsigned int hashValue = 5381;
        for (int i = 0; i < (int)username.size(); i++) {
            hashValue = hashValue * 33 + (unsigned char)username[i];
        }
        return (int)(hashValue % TABLE_SIZE);
    }

    static std::string hashPassword(std::string username, std::string password) {
        std::string salted = username + ":" + password;
        unsigned int hashValue = 5381;
        for (int i = 0; i < (int)salted.size(); i++) {
            hashValue = hashValue * 33 + (unsigned char)salted[i];
        }
        const char* digits = "0123456789ABCDEF";
        std::string hex = "00000000";
        for (int pos = 7; pos >= 0; pos--) {
            hex[pos] = digits[hashValue % 16];
            hashValue = hashValue / 16;
        }
        return hex;
    }

public:
    UserManager() {
        userCount = 0;
        for (int i = 0; i < TABLE_SIZE; i++) {
            buckets[i] = NULL;
        }
    }

    ~UserManager() {
        clear();
    }

    static std::string makeCode(std::string text) {
        return hashPassword(text, "EventPro");
    }

    static std::string passwordHashFor(std::string username, std::string password) {
        return hashPassword(username, password);
    }

    static bool isValidUsername(std::string username) {
        if (username.size() < 3 || username.size() > 20) return false;
        for (int i = 0; i < (int)username.size(); i++) {
            char c = username[i];
            bool ok = std::isalnum((unsigned char)c) || c == '_';
            if (!ok) return false;
        }
        return true;
    }

    static bool isValidPassword(std::string password) {
        if (password.size() < 4 || password.size() > 30) return false;
        for (int i = 0; i < (int)password.size(); i++) {
            if (password[i] == ' ' || password[i] == '|') return false;
        }
        return true;
    }

    int size() const { return userCount; }

    void clear() {
        for (int i = 0; i < TABLE_SIZE; i++) {
            UserNode* current = buckets[i];
            while (current != NULL) {
                UserNode* nextNode = current->next;
                delete current;
                current = nextNode;
            }
            buckets[i] = NULL;
        }
        userCount = 0;
    }

    User* findUser(std::string username) const {
        int index = hashFunction(username);
        UserNode* temp = buckets[index];
        while (temp != NULL) {
            if (temp->user.username == username) return &temp->user;
            temp = temp->next;
        }
        return NULL;
    }

    bool insertUser(User newUser) {
        if (!isValidUsername(newUser.username) || !isValidPassword(newUser.password)) return false;
        if (findUser(newUser.username) != NULL) return false;

        int index = hashFunction(newUser.username);
        UserNode* newNode = new UserNode;
        newNode->user = newUser;
        newNode->next = buckets[index];
        buckets[index] = newNode;
        userCount++;
        return true;
    }

    bool registerUser(std::string username, std::string password, bool isVIP) {
        if (!isValidPassword(password)) return false;
        User newUser;
        newUser.username = username;
        newUser.password = hashPassword(username, password);
        newUser.isVIP = isVIP;
        newUser.ticketsBought = 0;
        return insertUser(newUser);
    }

    User* login(std::string username, std::string password) const {
        User* found = findUser(username);
        if (found == NULL) return NULL;
        if (found->password != hashPassword(username, password)) return NULL;
        return found;
    }

    std::vector<User> getAllUsers() const {
        std::vector<User> allUsers;
        for (int i = 0; i < TABLE_SIZE; i++) {
            UserNode* temp = buckets[i];
            while (temp != NULL) {
                allUsers.push_back(temp->user);
                temp = temp->next;
            }
        }
        // simple sort by username (selection sort)
        for (int i = 0; i < (int)allUsers.size(); i++) {
            int minIndex = i;
            for (int j = i + 1; j < (int)allUsers.size(); j++) {
                if (allUsers[j].username < allUsers[minIndex].username) minIndex = j;
            }
            if (minIndex != i) {
                User temp = allUsers[i];
                allUsers[i] = allUsers[minIndex];
                allUsers[minIndex] = temp;
            }
        }
        return allUsers;
    }
};

#endif
