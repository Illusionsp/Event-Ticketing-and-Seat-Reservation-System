#ifndef MENUS_H
#define MENUS_H

#include "UiHelpers.h"

class Menus : public UiHelpers {
protected:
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

    void promoteNextWaiting(Event* event, int seatNumber) {
        std::string nextUser;
        if (!event->vipQueue->isEmpty()) nextUser = event->vipQueue->pop().username;
        else if (!event->waitlist->isEmpty()) nextUser = event->waitlist->dequeue();
        if (nextUser.empty()) return;
        event->seats->bookSeat(seatNumber, nextUser);
        double price = seatPrice(event, seatNumber);
        recordSale(event, nextUser, 1, price);
        addOrder("WAITLIST_ASSIGN", event, seatNumber, nextUser, price);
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
            return;
        }
        if (!event->waitlist->enqueue(currentUser)) {
            std::cout << yellow("  You are already on the waitlist.\n");
            return;
        }
        std::cout << green("  Added to the waitlist at position " +
                           std::to_string(event->waitlist->positionOf(currentUser)) + ".\n");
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
    }

    void registerFlow() {
        std::string username = getText("  Choose a username (3-20 letters, digits or _): ");
        if (!UserManager::isValidUsername(username)) {
            std::cout << red("  Invalid username. Use 3-20 letters, digits or _.\n");
            return;
        }
        if (userManager.findUser(username) != NULL) {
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
    }

    void listEvents() const {
        printEventTable(eventTable.getAllEvents());
        std::vector<int> chainLengths = eventTable.getChainLengths();
        std::ostringstream stats;
        stats << "  Hash table: " << eventTable.size() << " events, chain lengths [" << joinNumbers(chainLengths) << "]\n";
        std::cout << cyan(stats.str());
    }

    void searchEventsFlow() {
        std::string name = getLine("  Event name (blank = any): ");
        std::vector<Event*> matches;
        for (Event* event : eventTable.getAllEvents()) {
            if (containsIgnoreCase(event->name, name)) matches.push_back(event);
        }
        std::cout << cyan("  " + std::to_string(matches.size()) + " event(s) matched.\n");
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
        std::cout << "   1. Telebirr (simulated)\n   2. CBE Birr (simulated)\n   3. Bank card (simulated)\n";
        int method = getInt("  Payment method (0 = cancel): ", 0, 3);
        if (method == 0) {
            std::cout << yellow("  Payment cancelled. Your seats were released.\n");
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
        for (size_t i = 0; i < sortedSeats.size(); i++) {
            for (size_t j = i + 1; j < sortedSeats.size(); j++) {
                if (sortedSeats[j] < sortedSeats[i]) {
                    int tmp = sortedSeats[i]; sortedSeats[i] = sortedSeats[j]; sortedSeats[j] = tmp;
                }
            }
        }
        for (int seatNumber : sortedSeats) {
            addOrder("PURCHASE", event, seatNumber, currentUser, seatPrice(event, seatNumber));
            printETicket(event, seatNumber);
        }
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
        event->seats->releaseSeat(seatNumber);
        recordRefund(event, currentUser, 1, refund);
        addOrder("CANCEL", event, seatNumber, currentUser, -refund);
        undoStack.push(CancelRecord{event->id, seatNumber, currentUser, refund});
        std::cout << green("  Cancelled seat " + std::to_string(seatNumber) + ". Refund: " +
                           formatMoney(refund) + " to your original payment method.\n");
        promoteNextWaiting(event, seatNumber);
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
    }


    double refundAllSeats(Event* event) {
        double refundTotal = 0.0;
        std::vector<std::pair<int, std::string>> bookedSeats = event->seats->getBookedSeats();
        for (const std::pair<int, std::string>& seatAndOwner : bookedSeats) {
            double seatRefund = seatPrice(event, seatAndOwner.first);
            recordRefund(event, seatAndOwner.second, 1, seatRefund);
            addOrder("CANCEL", event, seatAndOwner.first, seatAndOwner.second, -seatRefund);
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
    }


    void salesReportFlow() {
        if (!requireAdmin()) return;
        int eventFilter = getInt("  Event ID (0 = all): ", 0, 1000000);
        std::string userFilter = getLine("  Username (blank = all): ");
        std::string actionFilter = toUpper(getLine("  Action PURCHASE/CANCEL/WAITLIST_ASSIGN (blank = all): "));
        if (actionFilter == "REFUND") actionFilter = "CANCEL";
        if (actionFilter == "ASSIGN") actionFilter = "WAITLIST_ASSIGN";
        std::string fromDate = getLine("  From date YYYY-MM-DD (blank = any): ");
        std::string toDate = getLine("  To date   YYYY-MM-DD (blank = any): ");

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
        }
        printLine();
        std::cout << bold("  " + std::to_string(selected.size()) + " order(s), sales " + formatMoney(sales) +
                          ", refunds " + formatMoney(refunds) + ", net " + formatMoney(net) + ")") << "\n";

    }

    void sortEventsFlow() {
        std::vector<Event*> events = eventTable.getAllEvents();
        Sorting::mergeSortEvents(events, EventSortKey::Price);
        std::cout << cyan("  Sorted by price (cheapest first) with merge sort.\n");
        printEventTable(events);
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

    void myTicketsFlow() {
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
                    std::cout << "      seat " << std::setw(3) << seatNumber << "  " << padRight(tierName(event, seatNumber), 10)
                              << "code " << code << "\n";
                }
                totalPaid += subtotal;
                ticketCount += static_cast<int>(mySeats.size());
            }
        }
        printLine();
        if (ticketCount == 0) std::cout << yellow("  You have no tickets yet.\n");
        std::cout << bold("  " + std::to_string(ticketCount) + " ticket(s), total paid " + formatMoney(totalPaid)) << "\n";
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
    }

    void logoutFlow() {
        if (!isLoggedIn()) {
            std::cout << yellow("  Nobody is logged in.\n");
            return;
        }
        std::cout << green("  Goodbye, " + currentUser + ". You are now logged out.\n");
        currentUser = "";
    }

    void accountMenu() {
        while (true) {
            int choice = chooseOption("Main > Account",
                {{"Login", "Sign in with your username"},
                 {"Register", "Create a new account"},
                 {"Logout", "Sign out of this account"}}, "Back to main menu");
            if (choice == 0) return;
            if (choice == 1) loginFlow();
            else if (choice == 2) registerFlow();
            else logoutFlow();
            pause();
        }
    }

    void browseMenu() {
        while (true) {
            int choice = chooseOption("Main > Browse Events",
                {{"List all events", "Every event and its free seats"},
                 {"Search by name", "Find events by name"},
                 {"Sort by price", "Cheapest first with merge sort"},
                 {"Seat grid", "Free, taken and your seats"}}, "Back to main menu");
            if (choice == 0) return;
            if (choice == 1) listEvents();
            else if (choice == 2) searchEventsFlow();
            else if (choice == 3) sortEventsFlow();
            else showVisualGrid();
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
                 {"Cancel a ticket", "Get a refund for a seat"},
                 {"Undo last cancel", "Take back your last cancel"},
                 {"My tickets", "Your seats and ticket codes"},
                 {"My waitlists", "See or leave a waiting line"}}, "Back to main menu");
            if (choice == 0) return;
            if (choice == 1) bookFlow();
            else if (choice == 2) cancelFlow();
            else if (choice == 3) undoFlow();
            else if (choice == 4) myTicketsFlow();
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
                 {"Sales/order report", "View orders and totals"}}, "Back to main menu");
            if (choice == 0) return;
            if (choice == 1) adminAddEvent();
            else if (choice == 2) cancelEventFlow();
            else salesReportFlow();
            pause();
        }
    }

    void handleMainChoice(int choice) {
        switch (choice) {
            case 1: accountMenu(); break;
            case 2: browseMenu(); break;
            case 3: bookingMenu(); break;
            case 4: adminMenu(); break;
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
                 {"Browse events", "Search by name, sort by price", ""},
                 {"My bookings", "Book, tickets, waitlists", needLogin},
                 {"Admin panel", "Events, sales reports", needAdmin}}, "Exit", hint);
            if (choice == 0) return;
            handleMainChoice(choice);
        }
    }

};

#endif
