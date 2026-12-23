// EventPro - other concepts (C++17): helpers, accounts, pricing, orders,
// undo stack usage and shared program state.
//
// Plain functions are used here (no 'inline'). The whole program is compiled
// from one file (ui/gui.cpp), so each function is only built once.

#ifndef EVENTPRO_CORE_H
#define EVENTPRO_CORE_H

#include "algorithms/EventHashTable.h"
#include "algorithms/SeatTree.h"
#include "algorithms/WaitlistQueue.h"
#include "algorithms/UndoStack.h"
#include "algorithms/MergeSort.h"
#include <map>
#include <ctime>
#include <cstdio>
#include <cctype>

// =============== Text & date helpers ===============
string formatMoney(double amount) {
    char buffer[40];
    snprintf(buffer, sizeof(buffer), "%.2f ETB", amount);
    return string(buffer);
}

string joinNumbers(const vector<int>& numbers) {
    string result;
    for (size_t i = 0; i < numbers.size(); i++) {
        if (i > 0) result += ", ";
        result += to_string(numbers[i]);
    }
    return result;
}

string nowTime() {
    time_t raw = time(nullptr);
    tm* value = localtime(&raw);
    char buffer[20];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", value);
    return string(buffer);
}

string compactTime() {
    string result;
    for (char ch : nowTime()) {
        if (ch != '-' && ch != ':' && ch != ' ') result += ch;
    }
    return result;
}

int daysInMonth(int year, int month) {
    static const int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    if (month == 2 && leap) return 29;
    return days[month - 1];
}

bool isValidDate(const string& date) {
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') return false;
    for (int pos : {0, 1, 2, 3, 5, 6, 8, 9}) {
        if (!isdigit((unsigned char)date[pos])) return false;
    }
    int year = stoi(date.substr(0, 4));
    int month = stoi(date.substr(5, 2));
    int day = stoi(date.substr(8, 2));
    if (year < 2000 || year > 2100 || month < 1 || month > 12 || day < 1) return false;
    return day <= daysInMonth(year, month);
}

string hashPassword(const string& username, const string& password) {
    string salted = username + ":" + password;
    unsigned int hashValue = 5381;
    for (char ch : salted) hashValue = hashValue * 33 + (unsigned char)ch;
    char buffer[12];
    snprintf(buffer, sizeof(buffer), "%08X", hashValue);
    return string(buffer);
}

string makeCode(const string& text) {
    return hashPassword(text, "EventPro");
}

// =============== Accounts ===============
struct UserAccount {
    string passwordHash;
};

map<string, UserAccount> users;

// =============== Records & shared program state ===============
struct OrderRecord {
    string time;
    string bookingId;
    string user;
    string action;   // PURCHASE / CANCEL / WAITLIST_ASSIGN
    string eventName;
    int eventId = 0;
    int seat = 0;
    string tier;
    double amount = 0;
    string ticketCode;
};

EventTable events;
vector<OrderRecord> orders;
UndoStack undoStack;             // 4. Stack for undo (LIFO)
string currentUser;
const int MAX_SEATS = 200;

bool isLoggedIn() { return !currentUser.empty(); }
bool isAdmin() { return currentUser == "admin"; }

void resetData() {
    events.addEvent(1, "Rock Concert", "Millennium Hall", "Concert", "2026-02-15", 500, 10);
    events.addEvent(2, "Tech Summit", "Skylight Hotel", "Conference", "2026-03-10", 1200, 10);
    users["admin"] = {hashPassword("admin", "admin123")};
    users["user1"] = {hashPassword("user1", "pass123")};
    users["user2"] = {hashPassword("user2", "pass123")};
}

// =============== Pricing & ticket helpers ===============
int frontSeatCount(const Event* event) {
    return (event->totalSeats + 4) / 5;
}

double seatPrice(const Event* event, int seat) {
    return (seat <= frontSeatCount(event)) ? event->price * 1.5 : event->price;
}

string tierName(const Event* event, int seat) {
    return (seat <= frontSeatCount(event)) ? "Front" : "Standard";
}

double totalPrice(const Event* event, const vector<int>& seats) {
    double total = 0;
    for (int seat : seats) total += seatPrice(event, seat);
    return total;
}

string ticketRef(const Event* event, int seat, const string& username) {
    string key = username + "#" + to_string(event->id) + "#" + to_string(seat);
    return "EP-" + to_string(event->id) + "-" + to_string(seat) + "-" + makeCode(key).substr(0, 4);
}

// =============== Orders ===============
string nextBookingId() {
    char suffix[16];
    snprintf(suffix, sizeof(suffix), "%04d", (int)orders.size() + 1);
    return "ORD-" + compactTime() + "-" + suffix;
}

void addOrder(const string& action, const Event* event, int seat,
              const string& username, double amount) {
    OrderRecord record;
    record.time = nowTime();
    record.bookingId = nextBookingId();
    record.user = username;
    record.action = action;
    record.eventName = (event != nullptr) ? event->name : "(deleted event)";
    record.eventId = (event != nullptr) ? event->id : 0;
    record.seat = seat;
    record.tier = (event != nullptr) ? tierName(event, seat) : "-";
    record.amount = amount;
    record.ticketCode = (event != nullptr) ? ticketRef(event, seat, username) : "-";
    orders.push_back(record);
}

// =============== Waitlist promotion ===============

// =============== Improved Waitlist promotion ===============
string promoteNextWaiting(Event* event, int seat) {
    if (event == nullptr) return "";
    if (!event->seats.getOwner(seat).empty()) {
        return "";
    }
    if (event->waitlist.isEmpty()) return "";
    string nextUser = event->waitlist.front();
    if (users.find(nextUser) == users.end()) {
        return "";
    }

    bool booked = event->seats.bookSeat(seat, nextUser);
    if (!booked) {
        return "";
    }
    event->waitlist.dequeue();

    double price = seatPrice(event, seat);

    addOrder("WAITLIST_ASSIGN", event, seat, nextUser, price);

    return "Seat " + to_string(seat) +
           " was successfully assigned to '" + nextUser +
           "' from the waitlist (" + formatMoney(price) +
           " charged to their saved payment method).";
}


#endif
