#ifndef UIHELPERS_H
#define UIHELPERS_H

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
#include <utility>
#include <cctype>

#include "../dsa/EventHashTable.h"
#include "../dsa/SeatBST.h"
#include "../dsa/WaitlistQueue.h"
#include "../dsa/VIPQueue.h"
#include "../dsa/UndoStack.h"
#include "../dsa/UserManager.h"
#include "../dsa/Sorting.h"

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


class UiHelpers {
protected:
    EventHashTable eventTable;
    UserManager userManager;
    UndoStack undoStack;
    std::vector<Event*> ownedEvents;
    std::vector<OrderRecord> orders;
    std::vector<CheckInRecord> checkIns;
    std::string currentUser;

    static constexpr const char* USERS_FILE = "eventpro_users.txt";
    static constexpr const char* EVENTS_FILE = "eventpro_events.txt";
    static constexpr const char* ORDERS_FILE = "eventpro_orders.txt";
    static constexpr const char* CHECKINS_FILE = "eventpro_checkins.txt";
    static const int MAX_SEATS = 200;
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
        for (size_t i = 0; i < hay.size(); i++) hay[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(hay[i])));
        for (size_t i = 0; i < lowNeedle.size(); i++) lowNeedle[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(lowNeedle[i])));
        return hay.find(lowNeedle) != std::string::npos;
    }

    static std::string toUpper(const std::string& text) {
        std::string result = text;
        for (size_t i = 0; i < result.size(); i++) result[i] = static_cast<char>(std::toupper(static_cast<unsigned char>(result[i])));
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

    Event* createEvent(int id, const std::string& name, const std::string& venue,
                       const std::string& category, const std::string& date,
                       double price, int seatCount) {
        Event* e = new Event;
        e->id = id;
        e->name = name;
        e->venue = venue;
        e->category = category;
        e->date = date;
        e->price = price;
        e->totalSeats = seatCount;
        e->seats = new SeatBST(seatCount);
        e->waitlist = new WaitlistQueue();
        e->vipQueue = new VIPQueue();
        if (!eventTable.insert(e)) {
            delete e->seats; delete e->waitlist; delete e->vipQueue; delete e;
            return nullptr;
        }
        ownedEvents.push_back(e);
        return e;
    }

    static void deleteEvent(Event* event) {
        delete event->seats;
        delete event->waitlist;
        delete event->vipQueue;
        delete event;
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


    bool isTicketCheckedIn(const std::string& code, CheckInRecord* record = nullptr) const {
        for (const CheckInRecord& item : checkIns) {
            if (item.ticketCode == code) {
                if (record != nullptr) *record = item;
                return true;
            }
        }
        return false;
    }

    void addCheckIn(const std::string& code) {
        checkIns.push_back(CheckInRecord{code, nowTime(), currentUser});
    }

    void removeCheckIn(const std::string& code) {
        for (size_t index = 0; index < checkIns.size(); index++) {
            if (checkIns[index].ticketCode == code) {
                checkIns.erase(checkIns.begin() + static_cast<std::ptrdiff_t>(index));
                return;
            }
        }
    }

    void clearCheckIns() {
        checkIns.clear();
    }






};

#endif
