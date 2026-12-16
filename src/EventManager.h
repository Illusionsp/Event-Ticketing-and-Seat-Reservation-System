#ifndef EVENTMANAGER_H
#define EVENTMANAGER_H

#include <iostream>
#include <iomanip>
#include <sstream>
#include <fstream>
#include <string>
#include <vector>
#include <queue>
#include <limits>
#include <chrono>
#include <ctime>
#include <random>
#include <algorithm>
#include <utility>
#include <cctype>
#include <initializer_list>
#include <unordered_map>

#include "EventHashTable.h"
#include "SeatBST.h"
#include "WaitlistQueue.h"
#include "VIPQueue.h"
#include "UndoStack.h"
#include "UserManager.h"
#include "VenueGraph.h"
#include "Sorting.h"

struct InputClosedException {};

struct OrderRecord {
    std::string time;
    std::string user;
    std::string action;   // PURCHASE / CANCEL / WAITLIST_ASSIGN
    std::string eventName;
    int eventId = 0;
    int seatNumber = 0;
    std::string tier;
    double amount = 0.0;
    std::string ticketCode;
    std::string bookingId;
};

struct CheckInRecord {
    std::string ticketCode;
    std::string time;
    std::string staffUser;
};

struct NotificationRecord {
    std::string time;
    std::string user;
    std::string message;
    bool unread = true;
};

class EventManager {
private:
    EventHashTable eventTable;
    UserManager userManager;
    UndoStack undoStack;
    VenueGraph venueGraph;
    std::vector<Event*> ownedEvents;
    std::vector<OrderRecord> orders;
    std::vector<CheckInRecord> checkIns;
    std::unordered_map<std::string, CheckInRecord> checkInIndex;
    std::vector<NotificationRecord> notifications;
    std::string currentUser;

    static constexpr const char* USERS_FILE = "eventpro_users.txt";
    static constexpr const char* EVENTS_FILE = "eventpro_events.txt";
    static constexpr const char* ORDERS_FILE = "eventpro_orders.txt";
    static constexpr const char* CHECKINS_FILE = "eventpro_checkins.txt";
    static constexpr const char* NOTIFICATIONS_FILE = "eventpro_notifications.txt";
    static constexpr const char* SALES_REPORT_FILE = "eventpro_sales_report.txt";
    static const int MAX_SEATS = 200;
    static const int HOLD_SECONDS = 120;
    bool loadedAtStart = false;

    static std::string colorize(const std::string& text, const std::string& code) {
        return "\033[" + code + "m" + text + "\033[0m";
    }

    static std::string green(const std::string& text) { return colorize(text, "32"); }

    static std::string red(const std::string& text) { return colorize(text, "31"); }

    static std::string yellow(const std::string& text) { return colorize(text, "33"); }

    static std::string cyan(const std::string& text) { return colorize(text, "36"); }

    static std::string bold(const std::string& text) { return colorize(text, "1"); }

    static std::string padRight(const std::string& text, size_t width) {
        if (text.size() + 1 > width) return text.substr(0, width - 1) + " ";
        return text + std::string(width - text.size(), ' ');
    }

    static std::string formatMoney(double amount) {
        std::ostringstream output;
        output << std::fixed << std::setprecision(2) << amount << " ETB";
        return output.str();
    }

    static std::string joinNumbers(const std::vector<int>& numbers) {
        std::ostringstream output;
        for (size_t index = 0; index < numbers.size(); index++) {
            if (index > 0) output << ", ";
            output << numbers[index];
        }
        return output.str();
    }

    static std::string nowTime() {
        std::time_t raw = std::time(nullptr);
        std::tm tmValue{};
#if defined(_WIN32)
        localtime_s(&tmValue, &raw);
#else
        localtime_r(&raw, &tmValue);
#endif
        char buffer[20];
        std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", &tmValue);
        return std::string(buffer);
    }

    static std::string compactTime() {
        std::string result;
        for (char letter : nowTime()) {
            if (letter != '-' && letter != ':' && letter != ' ') result += letter;
        }
        return result;
    }

    std::string nextBookingId() const {
        std::ostringstream output;
        output << "ORD-" << compactTime() << '-' << std::setw(4) << std::setfill('0')
               << (static_cast<int>(orders.size()) + 1);
        return output.str();
    }

    static bool containsIgnoreCase(const std::string& text, const std::string& needle) {
        if (needle.empty()) return true;
        std::string hay = text;
        std::string lowNeedle = needle;
        std::transform(hay.begin(), hay.end(), hay.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        std::transform(lowNeedle.begin(), lowNeedle.end(), lowNeedle.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return hay.find(lowNeedle) != std::string::npos;
    }

    static std::string toUpper(const std::string& text) {
        std::string result = text;
        std::transform(result.begin(), result.end(), result.begin(),
                       [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
        return result;
    }

    static std::string trim(const std::string& text) {
        size_t first = text.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) return "";
        size_t last = text.find_last_not_of(" \t\r\n");
        return text.substr(first, last - first + 1);
    }

    static void printLine() {
        std::cout << "  " << std::string(96, '-') << "\n";
    }

    std::string getLine(const std::string& prompt) {
        std::cout << prompt;
        std::string line;
        if (!std::getline(std::cin, line)) throw InputClosedException();
        return trim(line);
    }

    std::string getText(const std::string& prompt) {
        while (true) {
            std::string text = getLine(prompt);
            if (text.empty()) std::cout << red("  Input cannot be empty. Try again.\n");
            else if (text.find('|') != std::string::npos) std::cout << red("  The '|' character is not allowed.\n");
            else return text;
        }
    }

    static bool parseInt(const std::string& text, int& value) {
        std::stringstream parser(text);
        parser >> value;
        if (parser.fail()) return false;
        parser >> std::ws;
        return parser.eof();
    }

    static bool parseDouble(const std::string& text, double& value) {
        std::stringstream parser(text);
        parser >> value;
        if (parser.fail()) return false;
        parser >> std::ws;
        return parser.eof();
    }

    int getInt(const std::string& prompt, int minValue, int maxValue) {
        while (true) {
            std::string line = getLine(prompt);
            int value = 0;
            if (parseInt(line, value) && value >= minValue && value <= maxValue) return value;
            std::cout << red("  Please enter a whole number from " + std::to_string(minValue) +
                             " to " + std::to_string(maxValue) + ".\n");
        }
    }

    bool getYesNo(const std::string& prompt) {
        while (true) {
            std::string answer = getLine(prompt);
            for (char& letter : answer) letter = static_cast<char>(std::tolower(static_cast<unsigned char>(letter)));
            if (answer == "y" || answer == "yes") return true;
            if (answer == "n" || answer == "no") return false;
            std::cout << red("  Please answer y or n.\n");
        }
    }

    static int daysInMonth(int year, int month) {
        static const int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        bool leapYear = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
        if (month == 2 && leapYear) return 29;
        return days[month - 1];
    }

    static bool isValidDate(const std::string& date) {
        if (date.size() != 10 || date[4] != '-' || date[7] != '-') return false;
        for (int position : {0, 1, 2, 3, 5, 6, 8, 9}) {
            if (!std::isdigit(static_cast<unsigned char>(date[position]))) return false;
        }
        int year = std::stoi(date.substr(0, 4));
        int month = std::stoi(date.substr(5, 2));
        int day = std::stoi(date.substr(8, 2));
        if (year < 2000 || year > 2100 || month < 1 || month > 12 || day < 1) return false;
        return day <= daysInMonth(year, month);
    }

    std::string getDate(const std::string& prompt) {
        while (true) {
            std::string date = getLine(prompt);
            if (isValidDate(date)) return date;
            std::cout << red("  Use the format YYYY-MM-DD with a real date, e.g. 2026-02-15.\n");
        }
    }

    std::string getOptionalText(const std::string& label, const std::string& currentValue) {
        while (true) {
            std::string text = getLine("  " + label + " (blank = keep '" + currentValue + "'): ");
            if (text.empty()) return currentValue;
            if (text.find('|') != std::string::npos) {
                std::cout << red("  The '|' character is not allowed.\n");
                continue;
            }
            return text;
        }
    }

    std::string getOptionalDate(const std::string& label, const std::string& currentValue) {
        while (true) {
            std::string date = getLine("  " + label + " YYYY-MM-DD (blank = keep " + currentValue + "): ");
            if (date.empty()) return currentValue;
            if (isValidDate(date)) return date;
            std::cout << red("  Use a real date in YYYY-MM-DD format.\n");
        }
    }

    double getOptionalPrice(const std::string& label, double currentValue) {
        while (true) {
            std::string text = getLine("  " + label + " in ETB (blank = keep " +
                                       formatMoney(currentValue) + "): ");
            if (text.empty()) return currentValue;
            double value = 0.0;
            if (parseDouble(text, value) && value >= 1.0 && value <= 100000.0) return value;
            std::cout << red("  Enter a price from 1 to 100000 ETB, or leave it blank.\n");
        }
    }

    int getOptionalInt(const std::string& label, int currentValue, int minValue, int maxValue) {
        while (true) {
            std::string text = getLine("  " + label + " (blank = keep " +
                                       std::to_string(currentValue) + "): ");
            if (text.empty()) return currentValue;
            int value = 0;
            if (parseInt(text, value) && value >= minValue && value <= maxValue) return value;
            std::cout << red("  Enter a whole number from " + std::to_string(minValue) + " to " +
                             std::to_string(maxValue) + ", or leave it blank.\n");
        }
    }

    bool isLoggedIn() const { return !currentUser.empty(); }

    bool isAdmin() const { return currentUser == "admin"; }

    bool requireLogin() const {
        if (isLoggedIn()) return true;
        std::cout << red("  Please log in or register first (Main > Account).\n");
        return false;
    }

    bool requireAdmin() const {
        if (isAdmin()) return true;
        std::cout << red("  Admin only. Log in as 'admin' to use this option.\n");
        return false;
    }

    static Event* allocateEvent(int id, const std::string& name, const std::string& venue,
                                const std::string& category, const std::string& date,
                                double price, int seatCount) {
        Event* newEvent = new Event;
        newEvent->id = id;
        newEvent->name = name;
        newEvent->venue = venue;
        newEvent->category = category;
        newEvent->date = date;
        newEvent->price = price;
        newEvent->totalSeats = seatCount;
        newEvent->seats = new SeatBST(seatCount);
        newEvent->waitlist = new WaitlistQueue();
        newEvent->vipQueue = new VIPQueue();
        return newEvent;
    }

    static void deleteEvent(Event* event) {
        delete event->seats;
        delete event->waitlist;
        delete event->vipQueue;
        delete event;
    }

    Event* createEvent(int id, const std::string& name, const std::string& venue,
                       const std::string& category, const std::string& date,
                       double price, int seatCount) {
        Event* newEvent = allocateEvent(id, name, venue, category, date, price, seatCount);
        if (!eventTable.insert(newEvent)) {
            deleteEvent(newEvent);
            return nullptr;
        }
        ownedEvents.push_back(newEvent);
        return newEvent;
    }

    void deleteAllEvents() {
        eventTable.clear();
        for (Event* event : ownedEvents) deleteEvent(event);
        ownedEvents.clear();
    }

    void initSampleData() {
        createEvent(1, "Rock Concert", "Millennium Hall", "Concert", "2026-02-15", 500, 10);
        createEvent(2, "Tech Summit", "Skylight Hotel", "Conference", "2026-03-10", 1200, 10);
        userManager.registerUser("admin", "admin123", false);
        userManager.registerUser("vip1", "vip123", true);
        userManager.registerUser("user1", "pass123", false);
        venueGraph.loadDefaultVenue();
    }

    static void printEventHeader() {
        printLine();
        std::cout << "  " << bold(padRight("ID", 5) + padRight("Name", 20) + padRight("Category", 12) +
                                  padRight("Date", 12) + padRight("Venue", 18) + padRight("Price", 14) +
                                  padRight("Free", 8) + "Status") << "\n";
        printLine();
    }

    static void printEventRow(const Event* event) {
        std::string freeSeats = std::to_string(event->seats->countAvailable()) + "/" +
                                std::to_string(event->totalSeats);
        std::string status;
        if (event->isCancelled) status = red("CANCELLED");
        else if (event->seats->isSoldOut()) status = yellow("SOLD OUT");
        else status = green("OPEN");
        std::cout << "  " << padRight(std::to_string(event->id), 5) << padRight(event->name, 20)
                  << padRight(event->category, 12) << padRight(event->date, 12)
                  << padRight(event->venue, 18) << padRight(formatMoney(event->price), 14)
                  << padRight(freeSeats, 8) << status << "\n";
    }

    static void printEventTable(const std::vector<Event*>& events) {
        if (events.empty()) {
            std::cout << yellow("  (no events to show)\n");
            return;
        }
        printEventHeader();
        for (const Event* event : events) printEventRow(event);
        printLine();
    }

    Event* selectEvent(bool allowCancelled) {
        if (eventTable.isEmpty()) {
            std::cout << yellow("  There are no events yet.\n");
            return nullptr;
        }
        printEventTable(eventTable.getAllEvents());
        int eventId = getInt("  Enter event ID (0 = back): ", 0, 1000000);
        if (eventId == 0) return nullptr;
        Event* chosen = eventTable.find(eventId);
        if (chosen == nullptr) {
            std::cout << red("  No event has ID " + std::to_string(eventId) + ".\n");
            return nullptr;
        }
        if (chosen->isCancelled && !allowCancelled) {
            std::cout << red("  That event has been cancelled.\n");
            return nullptr;
        }
        return chosen;
    }

    static void printAvailableSeats(const Event* event) {
        std::cout << cyan("  Free seats: " + joinNumbers(event->seats->getAvailableSeats()) + "\n");
        std::cout << cyan("  Front seats 1-" + std::to_string(frontSeatCount(event)) + ": " +
                          formatMoney(event->price * 1.5) + " each. Other seats: " +
                          formatMoney(event->price) + " each.\n");
    }

    static int frontSeatCount(const Event* event) { return (event->totalSeats + 4) / 5; }

    static bool isFrontSeat(const Event* event, int seatNumber) { return seatNumber <= frontSeatCount(event); }

    static double seatPrice(const Event* event, int seatNumber) {
        return isFrontSeat(event, seatNumber) ? event->price * 1.5 : event->price;
    }

    static std::string tierName(const Event* event, int seatNumber) {
        return isFrontSeat(event, seatNumber) ? "Front" : "Standard";
    }

    static double totalPrice(const Event* event, const std::vector<int>& seats) {
        double total = 0.0;
        for (int seatNumber : seats) total += seatPrice(event, seatNumber);
        return total;
    }

    static std::string ticketRef(const Event* event, int seatNumber, const std::string& username) {
        std::string code = UserManager::makeCode(username + "#" + std::to_string(event->id) + "#" +
                                                 std::to_string(seatNumber)).substr(0, 4);
        return "EP-" + std::to_string(event->id) + "-" + std::to_string(seatNumber) + "-" + code;
    }

    bool findTicket(const std::string& code, Event*& foundEvent, int& foundSeat, std::string& foundUser) const {
        if (code.rfind("EP-", 0) != 0) return false;
        std::vector<std::string> parts;
        std::stringstream parser(code.substr(3));
        std::string part;
        while (std::getline(parser, part, '-')) parts.push_back(part);
        if (parts.size() != 3) return false;
        int eventId = 0;
        int seatNumber = 0;
        if (!parseInt(parts[0], eventId) || !parseInt(parts[1], seatNumber)) return false;
        Event* event = eventTable.find(eventId);
        if (event == nullptr || event->isCancelled) return false;
        std::string owner = event->seats->getOwner(seatNumber);
        if (owner.empty()) return false;
        if (ticketRef(event, seatNumber, owner) != code) return false;
        foundEvent = event;
        foundSeat = seatNumber;
        foundUser = owner;
        return true;
    }

    void rebuildCheckInIndex() {
        checkInIndex.clear();
        for (const CheckInRecord& record : checkIns) {
            checkInIndex[record.ticketCode] = record;
        }
    }

    bool isTicketCheckedIn(const std::string& code, CheckInRecord* record = nullptr) const {
        auto found = checkInIndex.find(code);
        if (found == checkInIndex.end()) return false;
        if (record != nullptr) *record = found->second;
        return true;
    }

    void addCheckIn(const std::string& code) {
        CheckInRecord record{code, nowTime(), currentUser};
        checkIns.push_back(record);
        checkInIndex[code] = record;
    }

    void removeCheckIn(const std::string& code) {
        checkInIndex.erase(code);
        for (size_t index = 0; index < checkIns.size(); index++) {
            if (checkIns[index].ticketCode == code) {
                checkIns.erase(checkIns.begin() + static_cast<std::ptrdiff_t>(index));
                return;
            }
        }
    }

    void clearCheckIns() {
        checkIns.clear();
        checkInIndex.clear();
    }

    int unreadNotificationCount(const std::string& username) const {
        int count = 0;
        for (const NotificationRecord& record : notifications) {
            if (record.user == username && record.unread) count++;
        }
        return count;
    }

    void addNotification(const std::string& username, const std::string& message) {
        if (username.empty()) return;
        notifications.push_back(NotificationRecord{nowTime(), username, message, true});
    }

    int showUnreadNotifications(const std::string& username) {
        std::vector<size_t> unread;
        for (size_t index = 0; index < notifications.size(); index++) {
            if (notifications[index].user == username && notifications[index].unread) unread.push_back(index);
        }
        if (unread.empty()) return 0;
        std::cout << bold("\n  " + std::to_string(unread.size()) + " unread notification(s):\n");
        for (size_t i = unread.size(); i > 0; --i) {
            const NotificationRecord& record = notifications[unread[i - 1]];
            std::cout << "    [" << record.time << "] " << record.message << "\n";
        }
        for (size_t index : unread) notifications[index].unread = false;
        return static_cast<int>(unread.size());
    }

    void markAllNotificationsRead(const std::string& username) {
        for (NotificationRecord& record : notifications) {
            if (record.user == username) record.unread = false;
        }
    }

    void notificationsFlow() {
        if (!requireLogin()) return;
        std::vector<size_t> mine;
        for (size_t index = 0; index < notifications.size(); index++) {
            if (notifications[index].user == currentUser) mine.push_back(index);
        }
        if (mine.empty()) {
            std::cout << yellow("  You have no notifications yet.\n");
            return;
        }
        int unread = unreadNotificationCount(currentUser);
        std::cout << bold("  Notifications for " + currentUser + " (" + std::to_string(unread) +
                          " unread):\n");
        printLine();
        for (size_t i = mine.size(); i > 0; --i) {
            const NotificationRecord& record = notifications[mine[i - 1]];
            std::string marker = record.unread ? yellow("[NEW] ") : "[READ] ";
            std::cout << "  " << marker << padRight(record.time, 18) << record.message << "\n";
        }
        printLine();
        if (unread > 0 && getYesNo("  Mark all as read? (y/n): ")) {
            markAllNotificationsRead(currentUser);
            autoSave();
            std::cout << green("  All notifications marked as read.\n");
        }
    }

    void recordSale(Event* event, const std::string& username, int seatCount, double amount) {
        event->ticketsSold += seatCount;
        event->revenue += amount;
        User* buyer = userManager.findUser(username);
        if (buyer != nullptr) buyer->ticketsBought += seatCount;
    }

    void recordRefund(Event* event, const std::string& username, int seatCount, double amount) {
        event->ticketsSold -= seatCount;
        event->revenue -= amount;
        User* buyer = userManager.findUser(username);
        if (buyer != nullptr && buyer->ticketsBought >= seatCount) buyer->ticketsBought -= seatCount;
    }

    void addOrder(const std::string& action, const Event* event, int seatNumber, const std::string& username, double amount) {
        OrderRecord record;
        record.time = nowTime();
        record.user = username;
        record.action = action;
        record.eventName = (event != nullptr) ? event->name : "(deleted event)";
        record.eventId = (event != nullptr) ? event->id : 0;
        record.seatNumber = seatNumber;
        record.tier = (event != nullptr) ? tierName(event, seatNumber) : "-";
        record.amount = amount;
        record.ticketCode = (event != nullptr) ? ticketRef(event, seatNumber, username) : "-";
        record.bookingId = nextBookingId();
        orders.push_back(record);
    }

    void autoSave() const {
        saveUsers();
        saveEvents();
        saveOrders();
        saveCheckIns();
        saveNotifications();
    }

    void promoteNextWaiting(Event* event, int seatNumber) {
        std::string nextUser;
        if (!event->vipQueue->isEmpty()) nextUser = event->vipQueue->pop().username;
        else if (!event->waitlist->isEmpty()) nextUser = event->waitlist->dequeue();
        if (nextUser.empty()) return;
        event->seats->bookSeat(seatNumber, nextUser);
        double price = seatPrice(event, seatNumber);
        recordSale(event, nextUser, 1, price);
        addOrder("WAITLIST_ASSIGN", event, seatNumber, nextUser, price);
        addNotification(nextUser, "Seat " + std::to_string(seatNumber) + " for '" + event->name +
                                  "' was assigned to you from the waitlist. Ticket " +
                                  ticketRef(event, seatNumber, nextUser) + ".");
        std::cout << cyan("  Seat " + std::to_string(seatNumber) + " was automatically given to '" +
                          nextUser + "' from the waitlist (" + formatMoney(price) +
                          " charged to their saved payment method).\n");
    }

    void offerWaitlist(Event* event) {
        std::cout << yellow("  " + event->name + " is SOLD OUT.\n");
        if (!getYesNo("  Join the waitlist? (y/n): ")) return;
        User* user = userManager.findUser(currentUser);
        if (user != nullptr && user->isVIP) {
            if (!event->vipQueue->push(user->username, user->ticketsBought)) {
                std::cout << yellow("  You are already in the VIP queue.\n");
                return;
            }
            std::cout << green("  Added to the VIP priority queue (priority " + std::to_string(user->ticketsBought) +
                               "). VIPs are served before the regular waitlist.\n");
            addNotification(currentUser, "You joined the VIP queue for '" + event->name + "'.");
            autoSave();
            return;
        }
        if (!event->waitlist->enqueue(currentUser)) {
            std::cout << yellow("  You are already on the waitlist.\n");
            return;
        }
        std::cout << green("  Added to the waitlist at position " +
                           std::to_string(event->waitlist->positionOf(currentUser)) + ".\n");
        addNotification(currentUser, "You joined the waitlist for '" + event->name + "' at position " +
                                     std::to_string(event->waitlist->positionOf(currentUser)) + ".");
        autoSave();
    }

    void loginFlow() {
        if (isLoggedIn()) std::cout << cyan("  Currently logged in as '" + currentUser + "'. Logging in again switches user.\n");
        std::string username = getText("  Username: ");
        std::string password = getText("  Password: ");
        User* user = userManager.login(username, password);
        if (user == nullptr) {
            std::cout << red("  Wrong username or password.\n");
            return;
        }
        currentUser = user->username;
        std::string roles = isAdmin() ? " [ADMIN]" : "";
        if (user->isVIP) roles += " [VIP]";
        std::cout << green("  Welcome, " + currentUser + roles + "!\n");
        if (showUnreadNotifications(currentUser) > 0) autoSave();
    }

    void registerFlow() {
        std::string username = getText("  Choose a username (3-20 letters, digits or _): ");
        if (!UserManager::isValidUsername(username)) {
            std::cout << red("  Invalid username. Use 3-20 letters, digits or _.\n");
            return;
        }
        if (userManager.findUser(username) != nullptr) {
            std::cout << red("  That username is already taken.\n");
            return;
        }
        std::string password = getText("  Choose a password (4-30 characters, no spaces): ");
        if (!UserManager::isValidPassword(password)) {
            std::cout << red("  Invalid password. Use 4-30 characters with no spaces.\n");
            return;
        }
        bool wantsVip = getYesNo("  Register as a VIP member? (y/n): ");
        userManager.registerUser(username, password, wantsVip);
        currentUser = username;
        std::cout << green("  Account created. You are now logged in as '" + username + "'.\n");
        addNotification(username, "Welcome to EventPro! Your account was created.");
        autoSave();
    }

    void listEvents() const {
        printEventTable(eventTable.getAllEvents());
        std::vector<int> chainLengths = eventTable.getChainLengths();
        std::ostringstream stats;
        stats << "  Hash table: " << eventTable.size() << " events in " << eventTable.getTableSize()
              << " buckets, load factor " << std::fixed << std::setprecision(2) << eventTable.loadFactor()
              << ", chain lengths [" << joinNumbers(chainLengths) << "]\n";
        std::cout << cyan(stats.str());
    }

    void browseByCategory() {
        std::vector<std::string> categories = eventTable.getCategories();
        if (categories.empty()) {
            std::cout << yellow("  There are no events yet.\n");
            return;
        }
        for (size_t index = 0; index < categories.size(); index++) {
            std::cout << "  " << (index + 1) << ". " << categories[index] << "\n";
        }
        int choice = getInt("  Choose a category (0 = back): ", 0, static_cast<int>(categories.size()));
        if (choice == 0) return;
        std::vector<Event*> matches = eventTable.findByCategory(categories[choice - 1]);
        std::cout << cyan("  " + std::to_string(matches.size()) + " event(s) in '" + categories[choice - 1] + "':\n");
        printEventTable(matches);
    }

    void dateRangeFlow() {
        std::string fromDate = getDate("  From date (YYYY-MM-DD): ");
        std::string toDate = getDate("  To date   (YYYY-MM-DD): ");
        if (fromDate > toDate) {
            std::swap(fromDate, toDate);
            std::cout << yellow("  The dates were in reverse order, so they were swapped.\n");
        }
        std::vector<Event*> matches = eventTable.findByDateRange(fromDate, toDate);
        std::cout << cyan("  " + std::to_string(matches.size()) + " event(s) from " + fromDate + " to " + toDate + ":\n");
        printEventTable(matches);
    }

    void searchEventsFlow() {
        std::string keyword = getLine("  Keyword (name/venue/category, blank = any): ");
        std::string category = getLine("  Category (blank = any): ");
        std::string fromDate = getLine("  From date YYYY-MM-DD (blank = any): ");
        if (!fromDate.empty() && !isValidDate(fromDate)) {
            std::cout << red("  Invalid from-date. Use YYYY-MM-DD.\n");
            return;
        }
        std::string toDate = getLine("  To date   YYYY-MM-DD (blank = any): ");
        if (!toDate.empty() && !isValidDate(toDate)) {
            std::cout << red("  Invalid to-date. Use YYYY-MM-DD.\n");
            return;
        }
        if (!fromDate.empty() && !toDate.empty() && fromDate > toDate) {
            std::swap(fromDate, toDate);
            std::cout << yellow("  The dates were in reverse order, so they were swapped.\n");
        }
        std::string minText = getLine("  Min price ETB (blank = any): ");
        std::string maxText = getLine("  Max price ETB (blank = any): ");
        double minPrice = -1.0;
        double maxPrice = -1.0;
        if (!minText.empty() && (!parseDouble(minText, minPrice) || minPrice < 0)) {
            std::cout << red("  Invalid min price.\n");
            return;
        }
        if (!maxText.empty() && (!parseDouble(maxText, maxPrice) || maxPrice < 0)) {
            std::cout << red("  Invalid max price.\n");
            return;
        }
        if (minPrice >= 0 && maxPrice >= 0 && minPrice > maxPrice) {
            std::swap(minPrice, maxPrice);
            std::cout << yellow("  Min/max prices were swapped.\n");
        }
        bool availableOnly = getYesNo("  Only events with free seats? (y/n): ");
        std::cout << "  Sort results: 0 = none, 1 = price, 2 = date, 3 = name\n";
        int sortChoice = getInt("  Sort by (0-3): ", 0, 3);

        std::vector<Event*> matches;
        for (Event* event : eventTable.getAllEvents()) {
            bool ok = true;
            if (!keyword.empty()) {
                ok = containsIgnoreCase(event->name, keyword) ||
                     containsIgnoreCase(event->venue, keyword) ||
                     containsIgnoreCase(event->category, keyword);
            }
            if (ok && !category.empty() && !containsIgnoreCase(event->category, category)) ok = false;
            if (ok && !fromDate.empty() && event->date < fromDate) ok = false;
            if (ok && !toDate.empty() && event->date > toDate) ok = false;
            if (ok && minPrice >= 0 && event->price < minPrice) ok = false;
            if (ok && maxPrice >= 0 && event->price > maxPrice) ok = false;
            if (ok && availableOnly && event->seats->countAvailable() == 0) ok = false;
            if (ok) matches.push_back(event);
        }
        if (sortChoice > 0) {
            const EventSortKey keys[3] = {EventSortKey::Price, EventSortKey::Date, EventSortKey::Name};
            Sorting::mergeSortEvents(matches, keys[sortChoice - 1]);
            std::cout << cyan("  Sorted with stable merge sort.\n");
        }

        std::cout << cyan("  " + std::to_string(matches.size()) + " event(s) matched (linear search over events).\n");
        printEventTable(matches);
    }

    void bookFlow() {
        if (!requireLogin()) return;
        Event* event = selectEvent(false);
        if (event == nullptr) return;
        if (event->seats->isSoldOut()) {
            offerWaitlist(event);
            return;
        }
        printAvailableSeats(event);
        int seatNumber = getInt("  Seat number (0 = first free seat): ", 0, event->totalSeats);
        if (seatNumber == 0) seatNumber = event->seats->findFirstAvailable();
        if (!event->seats->bookSeat(seatNumber, currentUser)) {
            std::cout << red("  Seat " + std::to_string(seatNumber) + " is already taken.\n");
            return;
        }
        completePurchase(event, std::vector<int>{seatNumber});
    }

    void multiBookFlow() {
        if (!requireLogin()) return;
        Event* event = selectEvent(false);
        if (event == nullptr) return;
        int freeSeats = event->seats->countAvailable();
        if (freeSeats == 0) {
            offerWaitlist(event);
            return;
        }
        printAvailableSeats(event);
        int seatCount = getInt("  How many seats? (1-" + std::to_string(freeSeats) + "): ", 1, freeSeats);
        std::vector<int> requestedSeats;
        for (int index = 1; index <= seatCount; index++) {
            requestedSeats.push_back(getInt("  Seat #" + std::to_string(index) + ": ", 1, event->totalSeats));
        }
        if (!event->seats->bookMultiple(requestedSeats, currentUser)) {
            std::cout << red("  Booking failed: a seat is taken or repeated. NO seats were booked (all-or-nothing).\n");
            return;
        }
        completePurchase(event, requestedSeats);
    }

    void printETicket(const Event* event, int seatNumber) const {
        std::string line(46, '-');
        std::cout << "\n  +" << line << "+\n";
        std::cout << "  |  " << bold(padRight("E-TICKET   " + event->name, 44)) << "|\n";
        std::cout << "  |  " << padRight("Date / Venue : " + event->date + ", " + event->venue, 44) << "|\n";
        std::cout << "  |  " << padRight("Seat         : " + std::to_string(seatNumber) + " (" +
                                         tierName(event, seatNumber) + ")", 44) << "|\n";
        std::cout << "  |  " << padRight("Price        : " + formatMoney(seatPrice(event, seatNumber)), 44) << "|\n";
        std::cout << "  |  " << padRight("Holder       : " + currentUser, 44) << "|\n";
        std::cout << "  |  " << green(padRight("Ticket code  : " + ticketRef(event, seatNumber, currentUser), 44)) << "|\n";
        std::cout << "  +" << line << "+\n";
    }

    bool checkout(const Event* event, const std::vector<int>& seats) {
        std::cout << bold("\n  CHECKOUT - " + event->name) << "\n";
        for (int seatNumber : seats) {
            std::cout << "    Seat " << std::setw(3) << seatNumber << "  " << padRight(tierName(event, seatNumber), 10)
                      << formatMoney(seatPrice(event, seatNumber)) << "\n";
        }
        std::cout << bold("    TOTAL: " + formatMoney(totalPrice(event, seats))) << "\n";
        std::cout << yellow("  Your seats are held for " + std::to_string(HOLD_SECONDS / 60) +
                            " minutes. Pay before the hold expires.\n");
        std::chrono::steady_clock::time_point holdStart = std::chrono::steady_clock::now();
        std::cout << "   1. Telebirr (simulated)\n   2. CBE Birr (simulated)\n   3. Bank card (simulated)\n";
        int method = getInt("  Payment method (0 = cancel): ", 0, 3);
        long long secondsUsed = std::chrono::duration_cast<std::chrono::seconds>(
                                    std::chrono::steady_clock::now() - holdStart).count();
        if (method == 0) {
            std::cout << yellow("  Payment cancelled. Your seats were released.\n");
            return false;
        }
        if (secondsUsed > HOLD_SECONDS) {
            std::cout << red("  Hold expired after " + std::to_string(HOLD_SECONDS) +
                             " seconds. Your seats were released. Please try again.\n");
            return false;
        }
        const char* names[3] = {"Telebirr", "CBE Birr", "Bank card"};
        std::cout << green("  Payment of " + formatMoney(totalPrice(event, seats)) + " received via " +
                           names[method - 1] + " (simulated).\n");
        return true;
    }

    void completePurchase(Event* event, const std::vector<int>& seats) {
        if (!checkout(event, seats)) {
            for (int seatNumber : seats) event->seats->releaseSeat(seatNumber);
            return;
        }
        recordSale(event, currentUser, static_cast<int>(seats.size()), totalPrice(event, seats));
        std::vector<int> sortedSeats = seats;
        std::sort(sortedSeats.begin(), sortedSeats.end());
        for (int seatNumber : sortedSeats) {
            addOrder("PURCHASE", event, seatNumber, currentUser, seatPrice(event, seatNumber));
            printETicket(event, seatNumber);
        }
        addNotification(currentUser, "Purchase confirmed for '" + event->name + "', seats " +
                                     joinNumbers(sortedSeats) + ", total " +
                                     formatMoney(totalPrice(event, sortedSeats)) + ".");
        autoSave();
    }

    void cancelFlow() {
        if (!requireLogin()) return;
        Event* event = selectEvent(false);
        if (event == nullptr) return;
        std::vector<int> mySeats = event->seats->getSeatsOwnedBy(currentUser);
        if (mySeats.empty()) {
            std::cout << yellow("  You have no seats for this event.\n");
            return;
        }
        std::cout << cyan("  Your seats: " + joinNumbers(mySeats) + "\n");
        int seatNumber = getInt("  Seat to cancel (0 = back): ", 0, event->totalSeats);
        if (seatNumber == 0) return;
        if (event->seats->getOwner(seatNumber) != currentUser) {
            std::cout << red("  Seat " + std::to_string(seatNumber) + " is not yours.\n");
            return;
        }
        double refund = seatPrice(event, seatNumber);
        std::string ticketCode = ticketRef(event, seatNumber, currentUser);
        event->seats->releaseSeat(seatNumber);
        recordRefund(event, currentUser, 1, refund);
        removeCheckIn(ticketCode);
        addOrder("CANCEL", event, seatNumber, currentUser, -refund);
        addNotification(currentUser, "Cancelled seat " + std::to_string(seatNumber) + " for '" +
                                     event->name + "'. Refund " + formatMoney(refund) + " issued.");
        undoStack.push(CancelRecord{event->id, seatNumber, currentUser, refund});
        std::cout << green("  Cancelled seat " + std::to_string(seatNumber) + ". Refund: " +
                           formatMoney(refund) + " to your original payment method.\n");
        promoteNextWaiting(event, seatNumber);
        autoSave();
    }

    void printUndoHistory() const {
        std::vector<CancelRecord> history = undoStack.toVector();
        std::cout << bold("  Undo history (" + std::to_string(history.size()) + " record(s), newest first):\n");
        for (size_t index = 0; index < history.size() && index < 5; index++) {
            const CancelRecord& record = history[index];
            Event* event = eventTable.find(record.eventId);
            std::string eventName = (event != nullptr) ? event->name : "deleted event";
            std::string marker = (index == 0) ? "  TOP -> " : "         ";
            std::cout << marker << eventName << ", seat " << record.seatNumber << ", user '"
                      << record.username << "', " << formatMoney(record.refundAmount) << "\n";
        }
    }

    void undoFlow() {
        if (!requireLogin()) return;
        printUndoHistory();
        CancelRecord lastCancel;
        if (!undoStack.peek(lastCancel)) {
            std::cout << yellow("  Nothing to undo.\n");
            return;
        }
        if (lastCancel.username != currentUser && !isAdmin()) {
            std::cout << red("  The most recent cancellation belongs to another user (stack = LIFO).\n");
            return;
        }
        undoStack.pop(lastCancel);
        Event* event = eventTable.find(lastCancel.eventId);
        if (event == nullptr || event->isCancelled) {
            std::cout << red("  Cannot undo: that event no longer exists.\n");
            return;
        }
        if (!event->seats->bookSeat(lastCancel.seatNumber, lastCancel.username)) {
            std::cout << red("  Cannot undo: seat " + std::to_string(lastCancel.seatNumber) +
                             " was already given to someone from the waitlist.\n");
            return;
        }
        double amount = seatPrice(event, lastCancel.seatNumber);
        recordSale(event, lastCancel.username, 1, amount);
        addOrder("PURCHASE", event, lastCancel.seatNumber, lastCancel.username, amount);
        addNotification(lastCancel.username, "Undo successful: seat " + std::to_string(lastCancel.seatNumber) +
                                             " for '" + event->name + "' is yours again.");
        autoSave();
        std::cout << green("  Undo successful: seat " + std::to_string(lastCancel.seatNumber) + " of " +
                           event->name + " is back with '" + lastCancel.username + "'.\n");
    }

    std::string seatCell(const Event* event, int seatNumber) const {
        SeatNode* seat = event->seats->find(seatNumber);
        std::ostringstream cell;
        if (seat == nullptr || !seat->isBooked) {
            cell << "[" << std::setw(3) << seatNumber << "]";
            return green(cell.str());
        }
        if (seat->bookedBy == currentUser) return yellow("[YOU]");
        return red("[XXX]");
    }

    void showVisualGrid() {
        Event* event = selectEvent(true);
        if (event == nullptr) return;
        const int SEATS_PER_ROW = 10;
        int rowCount = (event->totalSeats + SEATS_PER_ROW - 1) / SEATS_PER_ROW;
        std::cout << "\n  " << bold(event->name) << "  (" << event->date << ")\n";
        std::cout << "         " << bold("[============== STAGE ==============]") << "\n\n";
        for (int row = 0; row < rowCount; row++) {
            std::cout << "  Row " << static_cast<char>('A' + row) << "  ";
            for (int column = 1; column <= SEATS_PER_ROW; column++) {
                int seatNumber = row * SEATS_PER_ROW + column;
                if (seatNumber > event->totalSeats) break;
                std::cout << seatCell(event, seatNumber) << " ";
            }
            std::cout << "\n";
        }
        std::cout << "\n  Legend: " << green("[ 12] free") << "  " << red("[XXX] taken") << "  "
                  << yellow("[YOU] yours") << "\n";
        std::cout << "  Free " << event->seats->countAvailable() << " / " << event->totalSeats
                  << "   Waiting: " << event->waitlist->size() << " regular, "
                  << event->vipQueue->size() << " VIP\n";
    }

    std::string formatRoute(const std::vector<int>& route) const {
        std::string text;
        for (size_t index = 0; index < route.size(); index++) {
            if (index > 0) text += " -> ";
            text += venueGraph.getLocationName(route[index]);
        }
        return text;
    }

    void navigateVenue() {
        int locationCount = venueGraph.getLocationCount();
        for (int index = 0; index < locationCount; index++) {
            std::cout << "  " << std::setw(2) << (index + 1) << ". " << venueGraph.getLocationName(index) << "\n";
        }
        int start = getInt("  From (number): ", 1, locationCount) - 1;
        int end = getInt("  To   (number): ", 1, locationCount) - 1;
        std::vector<int> bfsRoute = venueGraph.bfsPath(start, end);
        int shortestDistance = 0;
        std::vector<int> dijkstraRoute = venueGraph.dijkstraPath(start, end, shortestDistance);
        if (bfsRoute.empty() || dijkstraRoute.empty()) {
            std::cout << red("  No route exists between those locations.\n");
            return;
        }
        std::cout << bold("\n  BFS (fewest stops):\n") << "    " << formatRoute(bfsRoute) << "\n    "
                  << (bfsRoute.size() - 1) << " step(s), " << venueGraph.pathDistance(bfsRoute) << " m\n";
        std::cout << bold("  Dijkstra (shortest distance):\n") << "    " << formatRoute(dijkstraRoute) << "\n    "
                  << (dijkstraRoute.size() - 1) << " step(s), " << shortestDistance << " m\n";
    }

    void adminAddEvent() {
        if (!requireAdmin()) return;
        std::string name = getText("  Event name: ");
        std::string venue = getText("  Venue: ");
        std::string category = getText("  Category (e.g. Concert, Conference, Sports): ");
        std::string date = getDate("  Date (YYYY-MM-DD): ");
        int price = getInt("  Ticket price in ETB (1-100000): ", 1, 100000);
        int seatCount = getInt("  Number of seats (1-" + std::to_string(MAX_SEATS) + "): ", 1, MAX_SEATS);
        int newId = eventTable.getMaxId() + 1;
        Event* created = createEvent(newId, name, venue, category, date, price, seatCount);
        if (created == nullptr) {
            std::cout << red("  Could not create the event.\n");
            return;
        }
        std::cout << green("  Event '" + name + "' created with ID " + std::to_string(newId) + ".\n");
        autoSave();
    }

    void adminEditEvent() {
        if (!requireAdmin()) return;
        Event* event = selectEvent(false);
        if (event == nullptr) return;

        const std::string oldName = event->name;
        const std::string oldVenue = event->venue;
        const std::string oldCategory = event->category;
        const std::string oldDate = event->date;
        const double oldPrice = event->price;
        const int oldSeatCount = event->totalSeats;
        const int bookedCount = event->seats->countBooked();
        const int waitingCount = event->waitlist->size() + event->vipQueue->size();
        const bool priceAndSeatsLocked = bookedCount > 0 || waitingCount > 0;

        std::cout << cyan("\n  Editing event " + std::to_string(event->id) + " - " + oldName + "\n");
        if (priceAndSeatsLocked) {
            std::cout << yellow("  " + std::to_string(bookedCount) + " booked seat(s), " +
                                std::to_string(waitingCount) + " person(s) waiting.\n");
            std::cout << yellow(std::string("  Price and seat count are locked while tickets or waiting lists exist, ") +
                                "so ticket tiers and refunds stay correct.\n");
        }

        std::string newName = getOptionalText("Name", oldName);
        std::string newVenue = getOptionalText("Venue", oldVenue);
        std::string newCategory = getOptionalText("Category", oldCategory);
        std::string newDate = getOptionalDate("Date", oldDate);
        double newPrice = oldPrice;
        int newSeatCount = oldSeatCount;
        if (!priceAndSeatsLocked) {
            newPrice = getOptionalPrice("Base price", oldPrice);
            newSeatCount = getOptionalInt("Number of seats", oldSeatCount, 1, MAX_SEATS);
        }

        std::vector<std::string> changes;
        if (newName != oldName) changes.push_back("name: '" + oldName + "' -> '" + newName + "'");
        if (newVenue != oldVenue) changes.push_back("venue: '" + oldVenue + "' -> '" + newVenue + "'");
        if (newCategory != oldCategory) {
            changes.push_back("category: '" + oldCategory + "' -> '" + newCategory + "'");
        }
        if (newDate != oldDate) changes.push_back("date: " + oldDate + " -> " + newDate);
        if (newPrice != oldPrice) {
            changes.push_back("price: " + formatMoney(oldPrice) + " -> " + formatMoney(newPrice));
        }
        if (newSeatCount != oldSeatCount) {
            changes.push_back("seats: " + std::to_string(oldSeatCount) + " -> " +
                              std::to_string(newSeatCount));
        }
        if (changes.empty()) {
            std::cout << yellow("  No changes made.\n");
            return;
        }

        std::string changeSummary;
        for (const std::string& change : changes) {
            if (!changeSummary.empty()) changeSummary += "; ";
            changeSummary += change;
            std::cout << "    - " << change << "\n";
        }
        if (!getYesNo("  Save these changes? (y/n): ")) {
            std::cout << yellow("  Edit cancelled. Nothing was changed.\n");
            return;
        }

        std::vector<std::string> affectedUsers;
        auto addAffectedUser = [&affectedUsers](const std::string& username) {
            if (!username.empty() &&
                std::find(affectedUsers.begin(), affectedUsers.end(), username) == affectedUsers.end()) {
                affectedUsers.push_back(username);
            }
        };
        for (const std::pair<int, std::string>& seat : event->seats->getBookedSeats()) {
            addAffectedUser(seat.second);
        }
        for (const std::string& username : event->waitlist->toVector()) addAffectedUser(username);
        for (const VIPRequest& request : event->vipQueue->toVector()) addAffectedUser(request.username);

        event->name = newName;
        event->venue = newVenue;
        event->category = newCategory;
        event->date = newDate;
        event->price = newPrice;
        if (newSeatCount != oldSeatCount) event->seats->buildSeats(newSeatCount);
        event->totalSeats = newSeatCount;
        for (const std::string& username : affectedUsers) {
            addNotification(username, "Event '" + oldName + "' details changed: " + changeSummary + ".");
        }
        autoSave();
        std::cout << green("  Event " + std::to_string(event->id) + " updated: " +
                           std::to_string(changes.size()) + " field(s) changed. Notified " +
                           std::to_string(affectedUsers.size()) + " user(s).\n");
    }

    void checkInFlow() {
        if (!requireAdmin()) return;
        std::string code = toUpper(getText("  Ticket code (EP-...): "));
        Event* event = nullptr;
        int seatNumber = 0;
        std::string holder;
        if (!findTicket(code, event, seatNumber, holder)) {
            std::cout << red("  Invalid ticket code, or the ticket is no longer active.\n");
            return;
        }

        std::cout << cyan("\n  Ticket verified:\n");
        std::cout << "    Code   : " << code << "\n";
        std::cout << "    Event  : " << event->name << " (" << event->date << ", " << event->venue << ")\n";
        std::cout << "    Seat   : " << seatNumber << " (" << tierName(event, seatNumber) << ")\n";
        std::cout << "    Holder : " << holder << "\n";
        std::cout << "    Price  : " << formatMoney(seatPrice(event, seatNumber)) << "\n";

        CheckInRecord previous;
        if (isTicketCheckedIn(code, &previous)) {
            std::cout << yellow("  Already checked in at " + previous.time + " by '" + previous.staffUser + "'.\n");
            return;
        }
        if (!getYesNo("  Mark this ticket as used / checked in? (y/n): ")) return;
        addCheckIn(code);
        addNotification(holder, "Your ticket " + code + " for '" + event->name + "' was checked in.");
        autoSave();
        std::cout << green("  Checked in successfully. Ticket marked as USED.\n");
    }

    double refundAllSeats(Event* event) {
        double refundTotal = 0.0;
        std::vector<std::pair<int, std::string>> bookedSeats = event->seats->getBookedSeats();
        for (const std::pair<int, std::string>& seatAndOwner : bookedSeats) {
            double seatRefund = seatPrice(event, seatAndOwner.first);
            recordRefund(event, seatAndOwner.second, 1, seatRefund);
            removeCheckIn(ticketRef(event, seatAndOwner.first, seatAndOwner.second));
            addOrder("CANCEL", event, seatAndOwner.first, seatAndOwner.second, -seatRefund);
            addNotification(seatAndOwner.second, "Event '" + event->name + "' was cancelled. Seat " +
                                                 std::to_string(seatAndOwner.first) + " refunded " +
                                                 formatMoney(seatRefund) + ".");
            refundTotal += seatRefund;
        }
        event->seats->releaseAll();
        return refundTotal;
    }

    void cancelEventFlow() {
        if (!requireAdmin()) return;
        Event* event = selectEvent(false);
        if (event == nullptr) return;
        int bookedCount = event->seats->countBooked();
        int waitingCount = event->waitlist->size() + event->vipQueue->size();
        std::cout << yellow("  " + event->name + ": " + std::to_string(bookedCount) + " booked seat(s), " +
                            std::to_string(waitingCount) + " person(s) waiting.\n");
        if (!getYesNo("  Cancel this event and refund everyone? (y/n): ")) return;
        double refundTotal = refundAllSeats(event);
        event->waitlist->clear();
        event->vipQueue->clear();
        int undoRemoved = undoStack.removeEventRecords(event->id);
        event->isCancelled = true;
        std::cout << green("  Event cancelled. Refunded " + std::to_string(bookedCount) + " seat(s) = " +
                           formatMoney(refundTotal) + ", cleared " + std::to_string(waitingCount) +
                           " waiting, removed " + std::to_string(undoRemoved) + " undo record(s).\n");
        autoSave();
    }

    void showRevenueReport() const {
        if (!requireAdmin()) return;
        std::vector<Event*> events = eventTable.getAllEvents();
        double grandTotal = 0.0;
        int ticketTotal = 0;
        printLine();
        std::cout << "  " << bold(padRight("ID", 5) + padRight("Event", 22) + padRight("Sold", 8) +
                                  padRight("Base price", 16) + "Revenue") << "\n";
        printLine();
        for (const Event* event : events) {
            std::string name = event->isCancelled ? event->name + " (X)" : event->name;
            std::cout << "  " << padRight(std::to_string(event->id), 5) << padRight(name, 22)
                      << padRight(std::to_string(event->ticketsSold), 8)
                      << padRight(formatMoney(event->price), 16) << formatMoney(event->revenue) << "\n";
            grandTotal += event->revenue;
            ticketTotal += event->ticketsSold;
        }
        printLine();
        std::cout << "  " << bold(padRight("TOTAL", 27) + padRight(std::to_string(ticketTotal), 24) +
                                  formatMoney(grandTotal)) << "\n";
    }

    void salesReportFlow() {
        if (!requireAdmin()) return;
        int eventFilter = getInt("  Event ID (0 = all): ", 0, 1000000);
        std::string userFilter = getLine("  Username (blank = all): ");
        std::string actionFilter = toUpper(getLine("  Action PURCHASE/CANCEL/WAITLIST_ASSIGN (blank = all): "));
        if (actionFilter == "REFUND") actionFilter = "CANCEL";
        if (actionFilter == "ASSIGN") actionFilter = "WAITLIST_ASSIGN";
        std::string fromDate = getLine("  From date YYYY-MM-DD (blank = any): ");
        if (!fromDate.empty() && !isValidDate(fromDate)) {
            std::cout << red("  Invalid from-date. Use YYYY-MM-DD.\n");
            return;
        }
        std::string toDate = getLine("  To date   YYYY-MM-DD (blank = any): ");
        if (!toDate.empty() && !isValidDate(toDate)) {
            std::cout << red("  Invalid to-date. Use YYYY-MM-DD.\n");
            return;
        }
        if (!fromDate.empty() && !toDate.empty() && fromDate > toDate) {
            std::swap(fromDate, toDate);
            std::cout << yellow("  Dates were swapped.\n");
        }

        std::vector<const OrderRecord*> selected;
        for (const OrderRecord& record : orders) {
            if (eventFilter != 0 && record.eventId != eventFilter) continue;
            if (!userFilter.empty() && !containsIgnoreCase(record.user, userFilter)) continue;
            if (!actionFilter.empty() && toUpper(record.action) != actionFilter) continue;
            std::string day = record.time.substr(0, 10);
            if (!fromDate.empty() && day < fromDate) continue;
            if (!toDate.empty() && day > toDate) continue;
            selected.push_back(&record);
        }
        if (selected.empty()) {
            std::cout << yellow("  No orders matched those filters.\n");
            return;
        }

        double sales = 0.0;
        double refunds = 0.0;
        double net = 0.0;
        int checkedIn = 0;
        std::cout << bold("\n  SALES / ORDER REPORT") << "\n";
        printLine();
        std::cout << "  " << bold(padRight("Time", 17) + padRight("Booking ID", 22) + padRight("User", 12) +
                                  padRight("Action", 16) + padRight("Event", 18) + padRight("Seat", 8) +
                                  padRight("Amount", 14) + "Ticket") << "\n";
        printLine();
        for (const OrderRecord* record : selected) {
            std::cout << "  " << padRight(record->time, 17)
                      << padRight(record->bookingId, 22)
                      << padRight(record->user, 12)
                      << padRight(record->action, 16)
                      << padRight(record->eventName, 18)
                      << padRight(std::to_string(record->seatNumber) + "(" + record->tier + ")", 8)
                      << padRight(formatMoney(record->amount), 14)
                      << record->ticketCode << "\n";
            net += record->amount;
            if (record->amount >= 0) sales += record->amount;
            else refunds += -record->amount;
            if (isTicketCheckedIn(record->ticketCode)) checkedIn++;
        }
        printLine();
        std::cout << bold("  " + std::to_string(selected.size()) + " order(s), sales " + formatMoney(sales) +
                          ", refunds " + formatMoney(refunds) + ", net " + formatMoney(net) +
                          ", checked-in " + std::to_string(checkedIn)) << "\n";

        if (getYesNo("  Export this report to " + std::string(SALES_REPORT_FILE) + "? (y/n): ")) {
            std::ofstream file(SALES_REPORT_FILE);
            if (!file) {
                std::cout << red("  Could not write the report file.\n");
                return;
            }
            file << "EVENTPRO SALES / ORDER REPORT\nGenerated: " << nowTime() << "\n\n";
            for (const OrderRecord* record : selected) {
                file << record->time << " | " << record->bookingId << " | " << record->user << " | "
                     << record->action << " | " << record->eventName << " | seat "
                     << record->seatNumber << " (" << record->tier << ") | "
                     << formatMoney(record->amount) << " | " << record->ticketCode << "\n";
            }
            file << "\nSales: " << formatMoney(sales) << "\nRefunds: " << formatMoney(refunds)
                 << "\nNet: " << formatMoney(net) << "\nChecked-in: " << checkedIn << "\n";
            std::cout << green("  Report saved to " + std::string(SALES_REPORT_FILE) + ".\n");
        }
    }

    void showTopSelling() const {
        if (!requireAdmin()) return;
        std::priority_queue<std::pair<int, int>> maxHeap;
        for (const Event* event : eventTable.getAllEvents()) {
            if (!event->isCancelled) maxHeap.push(std::make_pair(event->ticketsSold, -event->id));
        }
        if (maxHeap.empty()) {
            std::cout << yellow("  No active events.\n");
            return;
        }
        std::cout << bold("  Top-selling events (max-heap, top 5):\n");
        for (int rank = 1; rank <= 5 && !maxHeap.empty(); rank++) {
            const Event* event = eventTable.find(-maxHeap.top().second);
            maxHeap.pop();
            std::cout << "  #" << rank << "  " << padRight(event->name, 20) << std::setw(4)
                      << event->ticketsSold << " sold  " << green(std::string(event->ticketsSold, '#')) << "\n";
        }
    }

    static std::vector<int> makeRandomNumbers(int count) {
        std::mt19937 generator(42);
        std::uniform_int_distribution<int> distribution(1, 100000);
        std::vector<int> numbers;
        for (int index = 0; index < count; index++) numbers.push_back(distribution(generator));
        return numbers;
    }

    static void benchmarkOne(const std::string& name, const std::string& complexity,
                             const std::vector<int>& original, void (*sortFunction)(std::vector<int>&)) {
        std::vector<int> data = original;
        std::chrono::steady_clock::time_point startTime = std::chrono::steady_clock::now();
        sortFunction(data);
        std::chrono::steady_clock::time_point endTime = std::chrono::steady_clock::now();
        double milliseconds = std::chrono::duration<double, std::milli>(endTime - startTime).count();
        std::ostringstream timeText;
        timeText << std::fixed << std::setprecision(3) << milliseconds << " ms";
        std::string check = Sorting::isSorted(data) ? green("yes") : red("NO");
        std::cout << "  " << padRight(name, 18) << padRight(complexity, 22) << padRight(timeText.str(), 16)
                  << check << "\n";
    }

    static void runSearchDemo(const std::vector<int>& original) {
        int target = original[original.size() - 1];
        std::vector<int> sortedCopy = original;
        Sorting::mergeSort(sortedCopy);
        int linearComparisons = 0;
        int binaryComparisons = 0;
        Sorting::linearSearch(original, target, linearComparisons);
        Sorting::binarySearch(sortedCopy, target, binaryComparisons);
        std::cout << bold("\n  Searching for ") << target << ":\n";
        std::cout << "  Linear search (Week 4,  O(n)):     " << linearComparisons << " comparisons\n";
        std::cout << "  Binary search (Week 13, O(log n)): " << binaryComparisons << " comparisons\n";
    }

    void runSortingBenchmark() {
        int count = getInt("  How many random numbers? (100-10000): ", 100, 10000);
        std::vector<int> original = makeRandomNumbers(count);
        printLine();
        std::cout << "  " << bold(padRight("Algorithm", 18) + padRight("Complexity", 22) +
                                  padRight("Time", 16) + "Sorted?") << "\n";
        printLine();
        benchmarkOne("Bubble sort", "O(n^2)", original, Sorting::bubbleSort);
        benchmarkOne("Insertion sort", "O(n^2)", original, Sorting::insertionSort);
        benchmarkOne("Merge sort", "O(n log n)", original, Sorting::mergeSort);
        benchmarkOne("Quick sort", "O(n log n) average", original, Sorting::quickSort);
        benchmarkOne("Heap sort", "O(n log n)", original, Sorting::heapSort);
        printLine();
        runSearchDemo(original);
    }

    void printTreeDrawing(const SeatBST& tree) const {
        std::cout << cyan("  Read it sideways: root on the LEFT, bigger seats ABOVE a node, smaller BELOW. * = booked") << "\n\n";
        std::vector<std::string> lines = tree.drawSideways();
        for (const std::string& line : lines) {
            bool booked = line.find('*') != std::string::npos;
            std::cout << "    " << (booked ? red(line) : green(line)) << "\n";
        }
    }

    void showSeatTree() {
        Event* event = selectEvent(true);
        if (event == nullptr) return;
        const SeatBST& tree = *event->seats;
        std::cout << "\n  " << bold("Seat BST of " + event->name) << "  (root = seat " << tree.getRootSeat()
                  << ", height " << tree.height() << ", " << tree.getSeatCount() << " seats)\n\n";
        if (tree.getSeatCount() <= 63) printTreeDrawing(tree);
        else std::cout << yellow("  (more than 63 seats is too big to draw; the traversals are below)\n");
        std::cout << "\n  " << bold("Pre-order  (node, left, right): ") << joinNumbers(tree.preOrder()) << "\n";
        std::cout << "  " << bold("In-order   (left, node, right): ") << joinNumbers(tree.inOrder())
                  << cyan("   <- always sorted!") << "\n";
        std::cout << "  " << bold("Post-order (left, right, node): ") << joinNumbers(tree.postOrder()) << "\n";
        std::cout << cyan("\n  Built from the MIDDLE seat outwards, so the tree stays balanced: height ~ log2(N) + 1.\n");
    }

    void sortEventsFlow() {
        std::cout << "   1. Price (cheapest first)\n   2. Date (soonest first)\n"
                  << "   3. Name (A to Z)\n   4. Tickets sold (best sellers first)\n";
        int choice = getInt("  Sort by (0 = back): ", 0, 4);
        if (choice == 0) return;
        const EventSortKey keys[4] = {EventSortKey::Price, EventSortKey::Date,
                                      EventSortKey::Name, EventSortKey::TicketsSold};
        std::vector<Event*> events = eventTable.getAllEvents();
        Sorting::mergeSortEvents(events, keys[choice - 1]);
        std::cout << cyan("  Sorted with merge sort (stable: ties keep their ID order).\n");
        printEventTable(events);
        if (keys[choice - 1] == EventSortKey::TicketsSold) {
            for (const Event* event : events) {
                std::cout << "  " << padRight(event->name, 20) << event->ticketsSold << " sold\n";
            }
        }
    }

    static void printChain(int bucketIndex, const std::vector<std::string>& chain) {
        std::cout << "  [" << std::setw(2) << bucketIndex << "] ";
        if (chain.empty()) {
            std::cout << "(empty)\n";
            return;
        }
        for (const std::string& item : chain) std::cout << item << " -> ";
        std::cout << "NULL" << (chain.size() > 1 ? yellow("   <- collision, chained") : "") << "\n";
    }

    void showHashTables() const {
        std::ostringstream eventStats;
        eventStats << "  " << eventTable.size() << " events, load factor " << std::fixed
                   << std::setprecision(2) << eventTable.loadFactor() << "\n";
        std::cout << bold("  EVENT TABLE   bucket = eventId % " + std::to_string(eventTable.getTableSize())) << "\n";
        for (int bucket = 0; bucket < eventTable.getTableSize(); bucket++) {
            printChain(bucket, eventTable.getBucketChain(bucket));
        }
        std::cout << cyan(eventStats.str());
        std::ostringstream userStats;
        userStats << "  " << userManager.size() << " users, load factor " << std::fixed
                  << std::setprecision(2) << userManager.loadFactor() << "\n";
        std::cout << "\n" << bold("  USER TABLE    bucket = djb2(username) % " + std::to_string(userManager.getTableSize())) << "\n";
        for (int bucket = 0; bucket < userManager.getTableSize(); bucket++) {
            printChain(bucket, userManager.getBucketChain(bucket));
        }
        std::cout << cyan(userStats.str());
        std::cout << yellow("\n  Tip: keep adding events. Event ID 12 lands in the same bucket as ID 1 (12 % 11 = 1).\n");
    }

    void printWaitingStatus(const Event* event) const {
        int position = event->waitlist->positionOf(currentUser);
        if (position > 0) {
            std::cout << yellow("  Waiting for " + event->name + ": position " + std::to_string(position) +
                                " on the regular waitlist\n");
        }
        if (event->vipQueue->contains(currentUser)) {
            std::cout << yellow("  Waiting for " + event->name + ": in the VIP priority queue\n");
        }
    }

    void myTicketsFlow() const {
        if (!requireLogin()) return;
        double totalPaid = 0.0;
        int ticketCount = 0;
        std::cout << bold("  Tickets for " + currentUser) << "\n";
        printLine();
        for (const Event* event : eventTable.getAllEvents()) {
            std::vector<int> mySeats = event->seats->getSeatsOwnedBy(currentUser);
            if (!mySeats.empty()) {
                double subtotal = totalPrice(event, mySeats);
                std::cout << "  " << padRight(event->name, 20) << padRight(event->date, 12)
                          << padRight(formatMoney(subtotal), 16) << "seats " << joinNumbers(mySeats) << "\n";
                for (int seatNumber : mySeats) {
                    std::string code = ticketRef(event, seatNumber, currentUser);
                    std::string used = isTicketCheckedIn(code) ? yellow(" [USED]") : "";
                    std::cout << "      seat " << std::setw(3) << seatNumber << "  " << padRight(tierName(event, seatNumber), 10)
                              << "code " << code << used << "\n";
                }
                totalPaid += subtotal;
                ticketCount += static_cast<int>(mySeats.size());
            }
            printWaitingStatus(event);
        }
        printLine();
        if (ticketCount == 0) std::cout << yellow("  You have no tickets yet.\n");
        std::cout << bold("  " + std::to_string(ticketCount) + " ticket(s), total paid " + formatMoney(totalPaid)) << "\n";
    }

    void exportTicketsFlow() const {
        if (!requireLogin()) return;
        std::string filename = "eventpro_tickets_" + currentUser + ".txt";
        std::ofstream file(filename);
        if (!file) {
            std::cout << red("  Could not write " + filename + ".\n");
            return;
        }
        file << "EVENTPRO E-TICKETS FOR " << currentUser << "\n";
        file << "Exported: " << nowTime() << "\n\n";
        int count = 0;
        for (const Event* event : eventTable.getAllEvents()) {
            for (int seatNumber : event->seats->getSeatsOwnedBy(currentUser)) {
                std::string code = ticketRef(event, seatNumber, currentUser);
                file << "Event    : " << event->name << "\n"
                     << "Date     : " << event->date << "\n"
                     << "Venue    : " << event->venue << "\n"
                     << "Seat     : " << seatNumber << " (" << tierName(event, seatNumber) << ")\n"
                     << "Price    : " << formatMoney(seatPrice(event, seatNumber)) << "\n"
                     << "Holder   : " << currentUser << "\n"
                     << "Code     : " << code << "\n"
                     << "Status   : " << (isTicketCheckedIn(code) ? "USED" : "VALID") << "\n\n";
                count++;
            }
        }
        if (count == 0) file << "No tickets yet.\n";
        std::cout << green("  Saved " + std::to_string(count) + " ticket(s) to " + filename + ".\n");
    }

    void myWaitlistFlow() {
        if (!requireLogin()) return;
        std::vector<Event*> waiting;
        for (Event* event : eventTable.getAllEvents()) {
            if (event->waitlist->contains(currentUser) || event->vipQueue->contains(currentUser)) waiting.push_back(event);
        }
        if (waiting.empty()) {
            std::cout << yellow("  You are not on any waitlist.\n");
            return;
        }
        for (size_t index = 0; index < waiting.size(); index++) {
            std::cout << "  " << (index + 1) << ".";
            printWaitingStatus(waiting[index]);
        }
        int choice = getInt("  Leave which waitlist? (0 = back): ", 0, static_cast<int>(waiting.size()));
        if (choice == 0) return;
        Event* chosen = waiting[choice - 1];
        chosen->waitlist->removeUser(currentUser);
        chosen->vipQueue->removeUser(currentUser);
        std::cout << green("  You left the waitlist for " + chosen->name + ".\n");
        autoSave();
    }

    void orderHistoryFlow() {
        if (!requireLogin()) return;
        std::vector<OrderRecord> mine;
        for (const OrderRecord& record : orders) {
            if (record.user == currentUser) mine.push_back(record);
        }
        if (mine.empty()) {
            std::cout << yellow("  No order history yet.\n");
            return;
        }
        std::cout << bold("  Order / booking history for " + currentUser) << "\n";
        printLine();
        std::cout << "  " << bold(padRight("Time", 18) + padRight("Booking ID", 22) +
                                  padRight("Action", 16) + padRight("Event", 20) +
                                  padRight("Seat", 8) + padRight("Amount", 14) + "Ticket") << "\n";
        printLine();
        double net = 0.0;
        for (size_t i = mine.size(); i > 0; --i) {
            const OrderRecord& record = mine[i - 1];
            std::cout << "  " << padRight(record.time, 18)
                      << padRight(record.bookingId, 22)
                      << padRight(record.action, 16)
                      << padRight(record.eventName, 20)
                      << padRight(std::to_string(record.seatNumber) + "(" + record.tier + ")", 8)
                      << padRight(formatMoney(record.amount), 14)
                      << record.ticketCode << "\n";
            net += record.amount;
        }
        printLine();
        std::cout << bold("  " + std::to_string(mine.size()) + " record(s), net paid " + formatMoney(net)) << "\n";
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

    bool saveNotifications() const {
        std::ofstream file(NOTIFICATIONS_FILE);
        if (!file) return false;
        file << "#v1\n";
        for (const NotificationRecord& record : notifications) {
            file << record.time << '|' << record.user << '|' << record.message << '|'
                 << (record.unread ? 1 : 0) << '\n';
        }
        return static_cast<bool>(file);
    }

    void saveAllData() const {
        if (!saveUsers() || !saveEvents() || !saveOrders() || !saveCheckIns() || !saveNotifications()) {
            std::cout << red("  Could not write the data files.\n");
            return;
        }
        std::cout << green("  Saved " + std::to_string(userManager.size()) + " user(s), " +
                           std::to_string(eventTable.size()) + " event(s), " +
                           std::to_string(orders.size()) + " order record(s), " +
                           std::to_string(checkIns.size()) + " check-in(s), and " +
                           std::to_string(notifications.size()) + " notification(s).\n");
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
        Event* event = allocateEvent(id, parts[2], parts[3], parts[4], parts[5], price, seatCount);
        event->isCancelled = (cancelledFlag == 1);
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

    static bool readNotifications(std::vector<NotificationRecord>& loadedNotifications) {
        std::ifstream file(NOTIFICATIONS_FILE);
        if (!file) return true; // optional file for backward compatibility
        std::string line;
        if (!std::getline(file, line) || trim(line) != "#v1") return false;
        while (std::getline(file, line)) {
            line = trim(line);
            if (line.empty()) continue;
            std::vector<std::string> parts = splitLine(line);
            int unread = 0;
            if (parts.size() != 4 || !parseInt(parts[3], unread)) return false;
            loadedNotifications.push_back(NotificationRecord{parts[0], parts[1], parts[2], unread == 1});
        }
        return true;
    }

    void replaceAllData(const std::vector<User>& loadedUsers, const std::vector<Event*>& loadedEvents,
                        const std::vector<OrderRecord>& loadedOrders,
                        const std::vector<CheckInRecord>& loadedCheckIns,
                        const std::vector<NotificationRecord>& loadedNotifications) {
        deleteAllEvents();
        userManager.clear();
        undoStack.clear();
        orders.clear();
        clearCheckIns();
        notifications.clear();
        for (const User& user : loadedUsers) userManager.insertUser(user);
        for (Event* event : loadedEvents) {
            event->ticketsSold = event->seats->countBooked();
            event->revenue = 0.0;
            for (const std::pair<int, std::string>& seat : event->seats->getBookedSeats()) {
                event->revenue += seatPrice(event, seat.first);
            }
            if (eventTable.insert(event)) ownedEvents.push_back(event);
            else deleteEvent(event);
        }
        orders = loadedOrders;
        checkIns = loadedCheckIns;
        notifications = loadedNotifications;
        rebuildCheckInIndex();
        if (userManager.findUser(currentUser) == nullptr) currentUser = "";
    }

    bool tryLoadFiles() {
        std::vector<User> loadedUsers;
        std::vector<Event*> loadedEvents;
        std::vector<OrderRecord> loadedOrders;
        std::vector<CheckInRecord> loadedCheckIns;
        std::vector<NotificationRecord> loadedNotifications;
        if (!readUsers(loadedUsers) || !readEvents(loadedEvents) || !readOrders(loadedOrders) ||
            !readCheckIns(loadedCheckIns) || !readNotifications(loadedNotifications)) {
            for (Event* event : loadedEvents) deleteEvent(event);
            return false;
        }
        replaceAllData(loadedUsers, loadedEvents, loadedOrders, loadedCheckIns, loadedNotifications);
        return true;
    }

    void resetToSampleData() {
        if (!getYesNo("  Delete ALL bookings and restore the sample data? (y/n): ")) return;
        deleteAllEvents();
        userManager.clear();
        undoStack.clear();
        orders.clear();
        clearCheckIns();
        notifications.clear();
        currentUser = "";
        initSampleData();
        autoSave();
        std::cout << green("  Sample data restored. You were logged out.\n");
    }

    void loadAllData() {
        if (!tryLoadFiles()) {
            std::cout << red("  Could not load: the files are missing or damaged. Save first (Main > Tools > Save Data).\n");
            return;
        }
        std::cout << green("  Loaded " + std::to_string(userManager.size()) + " user(s), " +
                           std::to_string(eventTable.size()) + " event(s), " +
                           std::to_string(orders.size()) + " order(s), " +
                           std::to_string(checkIns.size()) + " check-in(s), and " +
                           std::to_string(notifications.size()) + " notification(s). Undo history was reset.\n");
    }

    struct MenuItem {
        std::string label;
        std::string description;
        std::string lockNote;
        MenuItem(const std::string& labelText, const std::string& descriptionText, const std::string& lockText = "")
            : label(labelText), description(descriptionText), lockNote(lockText) {}
    };

    static const int BOX_INNER = 62;

    static void boxRule() {
        std::cout << "  +" << std::string(BOX_INNER + 2, '-') << "+\n";
    }

    static void boxRow(const std::string& shown, int visibleLength) {
        int padding = BOX_INNER - visibleLength;
        if (padding < 0) padding = 0;
        std::cout << "  | " << shown << std::string(padding, ' ') << " |\n";
    }

    static void boxCentered(const std::string& text) {
        int left = (BOX_INNER - static_cast<int>(text.size())) / 2;
        if (left < 0) left = 0;
        std::string line = std::string(left, ' ') + text;
        boxRow(bold(cyan(line)), static_cast<int>(line.size()));
    }

    static void boxLeftRight(const std::string& left, const std::string& right) {
        int gap = BOX_INNER - static_cast<int>(left.size()) - static_cast<int>(right.size());
        if (gap < 1) gap = 1;
        boxRow(left + std::string(gap, ' ') + right, static_cast<int>(left.size()) + gap + static_cast<int>(right.size()));
    }

    void printBanner(const std::string& menuPath) const {
        std::string who = "guest (not logged in)";
        if (isLoggedIn()) {
            who = currentUser;
            if (isAdmin()) who += "  [ADMIN]";
            User* user = userManager.findUser(currentUser);
            if (user != nullptr && user->isVIP) who += "  [VIP]";
        }
        std::cout << "\n";
        boxRule();
        boxCentered("EVENT TICKETING & SEAT RESERVATION SYSTEM");
        boxCentered("EventPro  -  SWEG 3103 Data Structures");
        boxRule();
        boxLeftRight("User:  " + who, "Events: " + std::to_string(eventTable.size()));
        boxRow("Menu:  " + bold(menuPath), 7 + static_cast<int>(menuPath.size()));
        boxRule();
    }

    int chooseOption(const std::string& menuPath, const std::vector<MenuItem>& items,
                     const std::string& zeroLabel, const std::string& hint = "") {
        printBanner(menuPath);
        for (size_t index = 0; index < items.size(); index++) {
            const MenuItem& item = items[index];
            std::string number = "[" + std::to_string(index + 1) + "] ";
            std::string label = padRight(item.label, 20);
            int tagLength = item.lockNote.empty() ? 0 : static_cast<int>(item.lockNote.size()) + 2;
            int room = BOX_INNER - static_cast<int>(number.size()) - 20 - tagLength - 1;
            std::string description = item.description.substr(0, room);
            int gap = room - static_cast<int>(description.size()) + 1;
            std::string tag = item.lockNote.empty() ? "" : yellow("[" + item.lockNote + "]");
            boxRow(cyan(number) + bold(label) + colorize(description, "2") + std::string(gap, ' ') + tag, BOX_INNER);
        }
        boxRule();
        std::string zero = "[0] " + zeroLabel;
        boxRow(cyan("[0] ") + bold(zeroLabel), static_cast<int>(zero.size()));
        if (!hint.empty()) boxRow(yellow(hint), static_cast<int>(hint.size()));
        boxRule();
        int lastOption = static_cast<int>(items.size());
        int choice = getInt("  Enter a number (0-" + std::to_string(lastOption) + "): ", 0, lastOption);
        std::cout << "\n";
        return choice;
    }

    void pause() {
        getLine("\n  Press Enter to go back to the menu...");
    }

    void logoutFlow() {
        if (!isLoggedIn()) {
            std::cout << yellow("  Nobody is logged in.\n");
            return;
        }
        std::cout << green("  Goodbye, " + currentUser + ". You are now logged out.\n");
        currentUser = "";
    }

    void changePasswordFlow() {
        if (!requireLogin()) return;
        User* user = userManager.findUser(currentUser);
        if (user == nullptr) return;
        std::string current = getText("  Current password: ");
        if (userManager.login(currentUser, current) == nullptr) {
            std::cout << red("  Current password is incorrect.\n");
            return;
        }
        std::string newPassword = getText("  New password (4-30 characters, no spaces): ");
        if (!UserManager::isValidPassword(newPassword)) {
            std::cout << red("  Invalid password. Use 4-30 characters with no spaces or '|'.\n");
            return;
        }
        std::string confirm = getText("  Confirm new password: ");
        if (newPassword != confirm) {
            std::cout << red("  The passwords do not match.\n");
            return;
        }
        user->password = UserManager::passwordHashFor(currentUser, newPassword);
        addNotification(currentUser, "Your password was changed.");
        autoSave();
        std::cout << green("  Password changed. Use it the next time you log in.\n");
    }

    void accountMenu() {
        while (true) {
            int choice = chooseOption("Main > Account",
                {{"Login", "Sign in with your username"}, {"Register", "Create a new account"},
                 {"Change password", "Update your password"},
                 {"Logout", "Sign out of this account"}}, "Back to main menu");
            if (choice == 0) return;
            if (choice == 1) loginFlow();
            else if (choice == 2) registerFlow();
            else if (choice == 3) changePasswordFlow();
            else logoutFlow();
            pause();
        }
    }

    void browseMenu() {
        while (true) {
            int choice = chooseOption("Main > Browse Events",
                {{"List all events", "Every event and its free seats"},
                 {"Search / filter", "Name, category, date, price, free seats, sort"},
                 {"By category", "Concerts, conferences, ..."},
                 {"By date range", "Events between two dates"},
                 {"Sort events", "Merge sort by price, date, name"},
                 {"Seat grid", "Free, taken and your seats"},
                 {"Seat tree", "The seat BST and its traversals"}}, "Back to main menu");
            if (choice == 0) return;
            if (choice == 1) listEvents();
            else if (choice == 2) searchEventsFlow();
            else if (choice == 3) browseByCategory();
            else if (choice == 4) dateRangeFlow();
            else if (choice == 5) sortEventsFlow();
            else if (choice == 6) showVisualGrid();
            else showSeatTree();
            pause();
        }
    }

    void bookingMenu() {
        if (!requireLogin()) {
            pause();
            return;
        }
        while (isLoggedIn()) {
            int choice = chooseOption("Main > My Bookings",
                {{"Book a seat", "Pick a seat, pay, get a ticket"},
                 {"Book multiple", "Several seats, all or nothing"},
                 {"Cancel a ticket", "Get a refund for a seat"},
                 {"Undo last cancel", "Take back your last cancel"},
                 {"My tickets", "Your seats, codes, total paid"},
                 {"Order history", "Receipts: purchases/cancels/refunds"},
                 {"Export tickets", "Save your tickets to a text file"},
                 {"Notifications", "Read messages and alerts"},
                 {"My waitlists", "See or leave a waiting line"}}, "Back to main menu");
            if (choice == 0) return;
            if (choice == 1) bookFlow();
            else if (choice == 2) multiBookFlow();
            else if (choice == 3) cancelFlow();
            else if (choice == 4) undoFlow();
            else if (choice == 5) myTicketsFlow();
            else if (choice == 6) orderHistoryFlow();
            else if (choice == 7) exportTicketsFlow();
            else if (choice == 8) notificationsFlow();
            else myWaitlistFlow();
            pause();
        }
    }

    void adminMenu() {
        if (!requireAdmin()) {
            pause();
            return;
        }
        while (isAdmin()) {
            int choice = chooseOption("Main > Admin Panel",
                {{"Add event", "Create a new event"},
                 {"Cancel event", "Cancel it and refund everyone"},
                 {"Ticket check-in", "Verify a code and mark it used"},
                 {"Sales/order report", "Filter orders and export a report"},
                 {"Revenue report", "Income per event and in total"},
                 {"Top-selling events", "Ranking by tickets sold"},
                 {"Edit event", "Change details safely (price/seats when empty)"}}, "Back to main menu");
            if (choice == 0) return;
            if (choice == 1) adminAddEvent();
            else if (choice == 2) cancelEventFlow();
            else if (choice == 3) checkInFlow();
            else if (choice == 4) salesReportFlow();
            else if (choice == 5) showRevenueReport();
            else if (choice == 6) showTopSelling();
            else adminEditEvent();
            pause();
        }
    }

    void toolsMenu() {
        while (true) {
            int choice = chooseOption("Main > Tools",
                {{"Sorting benchmark", "Time 5 sorting algorithms"},
                 {"Hash table viewer", "See buckets and chains"},
                 {"Save data", "Write the data files now"},
                 {"Load data", "Reload the data files"},
                 {"Reset sample data", "Start again from scratch"}}, "Back to main menu",
                "Data is also saved automatically after every change.");
            if (choice == 0) return;
            if (choice == 1) runSortingBenchmark();
            else if (choice == 2) showHashTables();
            else if (choice == 3) saveAllData();
            else if (choice == 4) loadAllData();
            else resetToSampleData();
            pause();
        }
    }

    void handleMainChoice(int choice) {
        switch (choice) {
            case 1: accountMenu(); break;
            case 2: browseMenu(); break;
            case 3: bookingMenu(); break;
            case 4: navigateVenue(); pause(); break;
            case 5: adminMenu(); break;
            case 6: toolsMenu(); break;
            default: break;
        }
    }

    void mainMenuLoop() {
        while (true) {
            std::string needLogin = isLoggedIn() ? "" : "login";
            std::string needAdmin = isAdmin() ? "" : "admin";
            std::string hint = isLoggedIn() ? "" : "Demo accounts: admin/admin123  vip1/vip123  user1/pass123";
            int choice = chooseOption("Main",
                {{"Account", "Login, register, logout", ""},
                 {"Browse events", "Search, sort, see the seats", ""},
                 {"My bookings", "Book, tickets, orders, alerts", needLogin},
                 {"Venue navigation", "Find your way inside the venue", ""},
                 {"Admin panel", "Events, check-in, sales reports", needAdmin},
                 {"Tools", "Benchmark, hash view, save/load", ""}}, "Exit", hint);
            if (choice == 0) return;
            handleMainChoice(choice);
        }
    }

public:
    EventManager() {
        initSampleData();
        loadedAtStart = tryLoadFiles();
    }

    ~EventManager() {
        deleteAllEvents();
    }

    EventManager(const EventManager&) = delete;
    EventManager& operator=(const EventManager&) = delete;

    void run() {
        try {
            if (loadedAtStart) {
                std::cout << cyan("\n  Saved data from your last session was loaded "
                                  "(Main > Tools > Reset restores the sample data).\n");
            }
            mainMenuLoop();
            std::cout << green("  Goodbye! Thank you for using EventPro.\n");
        } catch (const InputClosedException&) {
            std::cout << "\n" << yellow("  Input closed. Exiting EventPro.\n");
        }
    }
};

#endif
