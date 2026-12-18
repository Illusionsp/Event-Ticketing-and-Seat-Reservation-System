#ifndef PERSISTENCE_H
#define PERSISTENCE_H

#include "UiHelpers.h"

class Persistence : public UiHelpers {
protected:
    void autoSave() const {
        saveUsers();
        saveEvents();
        saveOrders();
        saveCheckIns();
    }

    static std::vector<std::string> splitLine(const std::string& line) {
        std::vector<std::string> parts;
        std::stringstream stream(line);
        std::string part;
        while (std::getline(stream, part, '|')) parts.push_back(part);
        return parts;
    }

    bool saveUsers() const {
        std::ofstream file(USERS_FILE);
        if (!file) return false;
        file << "#v2\n";
        for (const User& user : userManager.getAllUsers()) {
            file << user.username << '|' << user.password << '|' << (user.isVIP ? 1 : 0) << '|'
                 << user.ticketsBought << '\n';
        }
        return static_cast<bool>(file);
    }

    static void writeEvent(std::ofstream& file, const Event* event) {
        file << "EVENT|" << event->id << '|' << event->name << '|' << event->venue << '|'
             << event->category << '|' << event->date << '|' << std::fixed << std::setprecision(2)
             << event->price << '|' << event->totalSeats << '|' << (event->isCancelled ? 1 : 0) << '\n';
        for (const std::pair<int, std::string>& seat : event->seats->getBookedSeats()) {
            file << "SEAT|" << seat.first << '|' << seat.second << '\n';
        }
        for (const std::string& username : event->waitlist->toVector()) file << "WAIT|" << username << '\n';
        for (const VIPRequest& request : event->vipQueue->toVector()) {
            file << "VIP|" << request.username << '|' << request.priority << '\n';
        }
    }

    bool saveEvents() const {
        std::ofstream file(EVENTS_FILE);
        if (!file) return false;
        for (const Event* event : eventTable.getAllEvents()) writeEvent(file, event);
        return static_cast<bool>(file);
    }

    bool saveOrders() const {
        std::ofstream file(ORDERS_FILE);
        if (!file) return false;
        file << "#v2\n";
        for (const OrderRecord& record : orders) {
            file << record.time << '|' << record.user << '|' << record.action << '|' << record.eventId << '|'
                 << record.eventName << '|' << record.seatNumber << '|' << record.tier << '|'
                 << std::fixed << std::setprecision(2) << record.amount << '|' << record.ticketCode << '|'
                 << record.bookingId << '\n';
        }
        return static_cast<bool>(file);
    }

    bool saveCheckIns() const {
        std::ofstream file(CHECKINS_FILE);
        if (!file) return false;
        file << "#v1\n";
        for (const CheckInRecord& record : checkIns) {
            file << record.ticketCode << '|' << record.time << '|' << record.staffUser << '\n';
        }
        return static_cast<bool>(file);
    }


    void saveAllData() const {
        if (!saveUsers() || !saveEvents() || !saveOrders() || !saveCheckIns()) {
            std::cout << red("  Could not write the data files.\n");
            return;
        }
        std::cout << green("  Saved " + std::to_string(userManager.size()) + " user(s), " +
                           std::to_string(eventTable.size()) + " event(s), " +
                           std::to_string(orders.size()) + " order record(s), and " +
                           std::to_string(checkIns.size()) + " check-in(s).\n");
    }

    static bool readUsers(std::vector<User>& loadedUsers) {
        std::ifstream file(USERS_FILE);
        if (!file) return false;
        std::string line;
        if (!std::getline(file, line) || trim(line) != "#v2") return false;
        while (std::getline(file, line)) {
            line = trim(line);
            if (line.empty()) continue;
            std::vector<std::string> parts = splitLine(line);
            int vipFlag = 0;
            User user;
            if (parts.size() != 4 || !parseInt(parts[2], vipFlag) || !parseInt(parts[3], user.ticketsBought)) return false;
            user.username = parts[0];
            user.password = parts[1];
            user.isVIP = (vipFlag == 1);
            if (user.ticketsBought < 0) user.ticketsBought = 0;
            loadedUsers.push_back(user);
        }
        return !loadedUsers.empty();
    }

    static Event* parseEventLine(const std::vector<std::string>& parts) {
        int id = 0, seatCount = 0, cancelledFlag = 0;
        double price = 0.0;
        if (parts.size() != 9) return nullptr;
        if (!parseInt(parts[1], id) || !parseDouble(parts[6], price) ||
            !parseInt(parts[7], seatCount) || !parseInt(parts[8], cancelledFlag)) return nullptr;
        if (id <= 0 || price < 0 || seatCount <= 0 || seatCount > MAX_SEATS || !isValidDate(parts[5])) return nullptr;
        Event* event = new Event;
        event->id = id;
        event->name = parts[2];
        event->venue = parts[3];
        event->category = parts[4];
        event->date = parts[5];
        event->price = price;
        event->totalSeats = seatCount;
        event->isCancelled = (cancelledFlag == 1);
        event->seats = new SeatBST(seatCount);
        event->waitlist = new WaitlistQueue();
        event->vipQueue = new VIPQueue();
        return event;
    }

    static bool applyDetailLine(Event* event, const std::vector<std::string>& parts) {
        int number = 0;
        if (parts[0] == "SEAT" && parts.size() == 3 && parseInt(parts[1], number)) {
            return event->seats->bookSeat(number, parts[2]);
        }
        if (parts[0] == "WAIT" && parts.size() == 2) return event->waitlist->enqueue(parts[1]);
        if (parts[0] == "VIP" && parts.size() == 3 && parseInt(parts[2], number)) {
            return event->vipQueue->push(parts[1], number);
        }
        return false;
    }

    static bool readEvents(std::vector<Event*>& loadedEvents) {
        std::ifstream file(EVENTS_FILE);
        if (!file) return false;
        std::string line;
        Event* currentEvent = nullptr;
        while (std::getline(file, line)) {
            line = trim(line);
            if (line.empty()) continue;
            std::vector<std::string> parts = splitLine(line);
            if (parts[0] == "EVENT") {
                currentEvent = parseEventLine(parts);
                if (currentEvent == nullptr) return false;
                loadedEvents.push_back(currentEvent);
            } else if (currentEvent == nullptr || !applyDetailLine(currentEvent, parts)) {
                return false;
            }
        }
        return true;
    }

    static bool readOrders(std::vector<OrderRecord>& loadedOrders) {
        std::ifstream file(ORDERS_FILE);
        if (!file) return true; // optional file for backward compatibility
        std::string line;
        std::string version;
        if (!std::getline(file, line)) return false;
        version = trim(line);
        if (version != "#v1" && version != "#v2") return false;
        while (std::getline(file, line)) {
            line = trim(line);
            if (line.empty()) continue;
            std::vector<std::string> parts = splitLine(line);
            int eventId = 0;
            int seatNumber = 0;
            double amount = 0.0;
            if (parts.size() != (version == "#v2" ? 10 : 9) ||
                !parseInt(parts[3], eventId) || !parseInt(parts[5], seatNumber) ||
                !parseDouble(parts[7], amount)) return false;
            OrderRecord record;
            record.time = parts[0];
            record.user = parts[1];
            record.action = parts[2];
            record.eventId = eventId;
            record.eventName = parts[4];
            record.seatNumber = seatNumber;
            record.tier = parts[6];
            record.amount = amount;
            record.ticketCode = parts[8];
            record.bookingId = (version == "#v2") ? parts[9] : "";
            loadedOrders.push_back(record);
        }
        return true;
    }

    static bool readCheckIns(std::vector<CheckInRecord>& loadedCheckIns) {
        std::ifstream file(CHECKINS_FILE);
        if (!file) return true; // optional file for backward compatibility
        std::string line;
        if (!std::getline(file, line) || trim(line) != "#v1") return false;
        while (std::getline(file, line)) {
            line = trim(line);
            if (line.empty()) continue;
            std::vector<std::string> parts = splitLine(line);
            if (parts.size() != 3) return false;
            loadedCheckIns.push_back(CheckInRecord{parts[0], parts[1], parts[2]});
        }
        return true;
    }


    void replaceAllData(const std::vector<User>& loadedUsers, const std::vector<Event*>& loadedEvents,
                        const std::vector<OrderRecord>& loadedOrders,
                        const std::vector<CheckInRecord>& loadedCheckIns) {
        deleteAllEvents();
        eventTable.clear();
        ownedEvents.clear();
        undoStack.clear();
        checkIns.clear();

        userManager = UserManager();
        for (const User& user : loadedUsers) {
            if (userManager.registerUser(user.username, "placeholder", user.isVIP)) {
                User* created = userManager.findUser(user.username);
                if (created != NULL) created->password = user.password;
            }
        }
        ownedEvents = loadedEvents;
        for (Event* event : ownedEvents) eventTable.insert(event);
        orders = loadedOrders;
        checkIns = loadedCheckIns;
    }

    bool tryLoadFiles() {
        std::vector<User> loadedUsers;
        std::vector<Event*> loadedEvents;
        std::vector<OrderRecord> loadedOrders;
        std::vector<CheckInRecord> loadedCheckIns;
        if (!readUsers(loadedUsers) || !readEvents(loadedEvents) || !readOrders(loadedOrders) ||
            !readCheckIns(loadedCheckIns)) {
            for (Event* event : loadedEvents) deleteEvent(event);
            return false;
        }
        replaceAllData(loadedUsers, loadedEvents, loadedOrders, loadedCheckIns);
        return true;
    }

    void loadAllData() {
        if (!tryLoadFiles()) {
            std::cout << red("  Could not load: the files are missing or damaged.\n");
            return;
        }
        std::cout << green("  Loaded " + std::to_string(userManager.size()) + " user(s), " +
                           std::to_string(eventTable.size()) + " event(s), " +
                           std::to_string(orders.size()) + " order(s), and " +
                           std::to_string(checkIns.size()) + " check-in(s). Undo history was reset.\n");
    }

};

#endif
