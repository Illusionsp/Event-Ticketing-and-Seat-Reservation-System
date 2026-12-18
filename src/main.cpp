// EventPro - compact presentation version (C++17)
// Features: accounts, hash table, BST seats, FIFO waitlist, VIP heap,
// undo stack, merge sort, top-selling max-heap, search by name,
// sort by price/value, sales/order report and cancel event.

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <list>
#include <map>
#include <queue>
#include <stack>
#include <string>
#include <vector>

using namespace std;

// =============== 2. BST of AVAILABLE seats ===============
struct SeatNode {
    int seat;
    SeatNode* left = nullptr;
    SeatNode* right = nullptr;

    explicit SeatNode(int value) : seat(value) {}
};

class SeatTree {
private:
    SeatNode* root = nullptr;
    int availableCount = 0;

    SeatNode* insertSeat(SeatNode* node, int seat) {
        if (node == nullptr) {
            ++availableCount;
            return new SeatNode(seat);
        }
        if (seat < node->seat) node->left = insertSeat(node->left, seat);
        if (seat > node->seat) node->right = insertSeat(node->right, seat);
        return node;
    }

    SeatNode* removeSeat(SeatNode* node, int seat) {
        if (node == nullptr) return nullptr;

        if (seat < node->seat) {
            node->left = removeSeat(node->left, seat);
        } else if (seat > node->seat) {
            node->right = removeSeat(node->right, seat);
        } else {
            if (node->left == nullptr) {
                SeatNode* child = node->right;
                delete node;
                --availableCount;
                return child;
            }
            if (node->right == nullptr) {
                SeatNode* child = node->left;
                delete node;
                --availableCount;
                return child;
            }
            SeatNode* smallest = node->right;
            while (smallest->left != nullptr) smallest = smallest->left;
            node->seat = smallest->seat;
            node->right = removeSeat(node->right, smallest->seat);
        }
        return node;
    }

    void buildBalanced(int low, int high) {
        if (low > high) return;
        int mid = low + (high - low) / 2;
        add(mid);
        buildBalanced(low, mid - 1);
        buildBalanced(mid + 1, high);
    }

    void collect(SeatNode* node, vector<int>& seats) const {
        if (node == nullptr) return;
        collect(node->left, seats);
        seats.push_back(node->seat);
        collect(node->right, seats);
    }

    void destroy(SeatNode* node) {
        if (node == nullptr) return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

public:
    explicit SeatTree(int totalSeats = 0) {
        buildBalanced(1, totalSeats);
    }

    SeatTree(const SeatTree&) = delete;
    SeatTree& operator=(const SeatTree&) = delete;

    ~SeatTree() {
        destroy(root);
    }

    void add(int seat) {
        root = insertSeat(root, seat);
    }

    void take(int seat) {
        root = removeSeat(root, seat);
    }

    bool has(int seat) const {
        SeatNode* current = root;
        while (current != nullptr) {
            if (seat == current->seat) return true;
            current = (seat < current->seat) ? current->left : current->right;
        }
        return false;
    }

    int count() const {
        return availableCount;
    }

    vector<int> availableSeats() const {
        vector<int> seats;
        collect(root, seats);
        return seats;
    }
};

// =============== 5. VIP priority queue (max-heap) ===============
struct VIPRequest {
    string user;
    int priority;
    int order;
};

class VIPQueue {
private:
    vector<VIPRequest> heap;
    int nextOrder = 1;

    bool before(const VIPRequest& a, const VIPRequest& b) const {
        if (a.priority != b.priority) return a.priority > b.priority;
        return a.order < b.order;
    }

    void siftUp(int index) {
        while (index > 0) {
            int parent = (index - 1) / 2;
            if (!before(heap[index], heap[parent])) break;
            swap(heap[index], heap[parent]);
            index = parent;
        }
    }

    void siftDown(int index) {
        while (true) {
            int best = index;
            int left = 2 * index + 1;
            int right = 2 * index + 2;
            if (left < (int)heap.size() && before(heap[left], heap[best])) best = left;
            if (right < (int)heap.size() && before(heap[right], heap[best])) best = right;
            if (best == index) break;
            swap(heap[index], heap[best]);
            index = best;
        }
    }

public:
    void push(const string& user, int priority) {
        if (contains(user)) return;
        heap.push_back({user, priority, nextOrder++});
        siftUp((int)heap.size() - 1);
    }

    bool pop(string& user) {
        if (heap.empty()) return false;
        user = heap[0].user;
        heap[0] = heap.back();
        heap.pop_back();
        if (!heap.empty()) siftDown(0);
        return true;
    }

    bool contains(const string& user) const {
        for (const VIPRequest& request : heap) {
            if (request.user == user) return true;
        }
        return false;
    }

    int size() const {
        return (int)heap.size();
    }

    void clear() {
        heap.clear();
        nextOrder = 1;
    }
};

// =============== 1. Hash table of events ===============
struct Event {
    int id;
    string name;
    string venue;
    int totalSeats;
    int price;
    int sold = 0;
    double revenue = 0.0;
    bool cancelled = false;

    SeatTree seats;
    queue<string> waitlist;   // 3. FIFO waitlist
    VIPQueue vip;             // VIP priority queue

    Event(int eventId, string eventName, string eventVenue, int total, int ticketPrice)
        : id(eventId),
          name(move(eventName)),
          venue(move(eventVenue)),
          totalSeats(total),
          price(ticketPrice),
          seats(total) {}
};

class EventTable {
private:
    static const int BUCKETS = 7;
    list<Event> buckets[BUCKETS];

    int hashId(int id) const {
        int value = id % BUCKETS;
        return value < 0 ? value + BUCKETS : value;
    }

public:
    bool addEvent(int id, const string& name, const string& venue, int totalSeats, int price) {
        if (findEvent(id) != nullptr) return false;
        buckets[hashId(id)].emplace_back(id, name, venue, totalSeats, price);
        return true;
    }

    Event* findEvent(int id) {
        if (id <= 0) return nullptr;
        for (Event& event : buckets[hashId(id)]) {
            if (event.id == id) return &event;
        }
        return nullptr;
    }

    vector<Event*> all(bool activeOnly = true) {
        vector<Event*> result;
        for (list<Event>& bucket : buckets) {
            for (Event& event : bucket) {
                if (!activeOnly || !event.cancelled) result.push_back(&event);
            }
        }
        sort(result.begin(), result.end(), [](Event* a, Event* b) { return a->id < b->id; });
        return result;
    }
};

// =============== Shared program state ===============
struct Account {
    string password;
    bool admin;
    bool vip;
};

struct Booking {
    int ticketId;
    int eventId;
    int seat;
    string user;
    bool active;
    int price;
};

struct Order {
    string time;
    string user;
    string action;      // BUY / WAITLIST_ASSIGN / REFUND / UNDO
    int eventId;
    string eventName;
    int seat;
    double amount;
    int ticketId;
};

EventTable events;
map<string, Account> users = {
    {"admin", {"admin123", true, false}},
    {"vip1", {"vip123", false, true}},
    {"user1", {"pass123", false, false}}
};
vector<Booking> bookings;
stack<Booking> cancelHistory;  // 4. Stack for undo
vector<Order> orders;
int nextTicketId = 1000;
string currentUser;
bool currentAdmin = false;
bool currentVip = false;

// =============== Input and text helpers ===============
string lower(const string& text) {
    string result = text;
    for (char& ch : result) ch = (char)tolower((unsigned char)ch);
    return result;
}

string trim(const string& text) {
    size_t start = 0;
    while (start < text.size() && isspace((unsigned char)text[start])) ++start;
    size_t end = text.size();
    while (end > start && isspace((unsigned char)text[end - 1])) --end;
    return text.substr(start, end - start);
}

string nowTime() {
    time_t raw = time(nullptr);
    tm* local = localtime(&raw);
    char buffer[20];
    strftime(buffer, sizeof(buffer), "%m-%d %H:%M", local);
    return string(buffer);
}

string askText(const string& prompt) {
    cout << prompt << " ";
    string answer;
    if (!getline(cin, answer)) {
        cout << "\nInput closed. Goodbye!\n";
        exit(0);
    }
    return trim(answer);
}

int askNumber(const string& prompt) {
    while (true) {
        string input = askText(prompt);
        try {
            size_t used = 0;
            int value = stoi(input, &used);
            if (used == input.size()) return value;
        } catch (...) {
            // Show the friendly error below.
        }
        cout << "  Please enter a whole number.\n";
    }
}

bool yesNo(const string& prompt) {
    string answer = lower(askText(prompt + " (y/n):"));
    return answer == "y" || answer == "yes";
}

void pause() {
    askText("Press Enter to continue...");
}

bool requireAdmin() {
    if (!currentAdmin) {
        cout << "  Admin only.\n";
        pause();
        return false;
    }
    return true;
}

// =============== 6. Merge sort for events ===============
bool comesBefore(const Event* a, const Event* b, int key) {
    if (key == 1) return a->price < b->price;
    if (key == 2) return a->price > b->price;
    return a->sold > b->sold;              // key 3: tickets sold
}

void mergeRange(vector<Event*>& items, vector<Event*>& buffer, int left, int mid, int right, int key) {
    int i = left;
    int j = mid + 1;
    int k = left;
    while (i <= mid && j <= right) {
        if (comesBefore(items[j], items[i], key)) buffer[k++] = items[j++];
        else buffer[k++] = items[i++];
    }
    while (i <= mid) buffer[k++] = items[i++];
    while (j <= right) buffer[k++] = items[j++];
    for (int p = left; p <= right; ++p) items[p] = buffer[p];
}

void mergeSortRange(vector<Event*>& items, vector<Event*>& buffer, int left, int right, int key) {
    if (left >= right) return;
    int mid = left + (right - left) / 2;
    mergeSortRange(items, buffer, left, mid, key);
    mergeSortRange(items, buffer, mid + 1, right, key);
    mergeRange(items, buffer, left, mid, right, key);
}

void mergeSortEvents(vector<Event*>& items, int key) {
    if (items.size() < 2) return;
    vector<Event*> buffer(items.size());
    mergeSortRange(items, buffer, 0, (int)items.size() - 1, key);
}

// =============== Core operations ===============
void addOrder(const string& user, const string& action, const Event* event, int seat, double amount, int ticketId) {
    orders.push_back({nowTime(), user, action, event ? event->id : 0,
                      event ? event->name : "-", seat, amount, ticketId});
}

string checkSeat(Event* event, int seat) {
    if (event == nullptr) return "Event not found.";
    if (event->cancelled) return "That event was cancelled.";
    if (event->seats.has(seat)) return "Seat " + to_string(seat) + " is AVAILABLE.";
    return "Seat " + to_string(seat) + " is NOT available.";
}

string buyTicket(Event* event, int seat, const string& user, bool promoted = false) {
    if (event == nullptr || event->cancelled) return "Event not found or cancelled.";
    if (!event->seats.has(seat)) return "Seat " + to_string(seat) + " is not available.";

    event->seats.take(seat);
    int ticketId = nextTicketId++;
    bookings.push_back({ticketId, event->id, seat, user, true, event->price});
    ++event->sold;
    event->revenue += event->price;
    addOrder(user, promoted ? "WAITLIST_ASSIGN" : "BUY", event, seat, event->price, ticketId);

    return "Ticket #" + to_string(ticketId) + " booked for " + user +
           " | " + event->name + " | seat " + to_string(seat) +
           " | " + to_string(event->price) + " ETB.";
}

bool inWaitlist(const Event* event, const string& user) {
    if (event == nullptr) return false;
    queue<string> copy = event->waitlist;
    while (!copy.empty()) {
        if (copy.front() == user) return true;
        copy.pop();
    }
    return false;
}

string promoteNextWaiting(Event* event, int seat) {
    string user;
    if (event->vip.pop(user)) {
        return " VIP " + user + " got the seat first. " + buyTicket(event, seat, user, true);
    }
    if (!event->waitlist.empty()) {
        user = event->waitlist.front();
        event->waitlist.pop();
        return " " + user + " got the seat from the FIFO waitlist. " + buyTicket(event, seat, user, true);
    }
    return " Seat " + to_string(seat) + " is available again.";
}

string cancelTicketById(int ticketId, const string& user) {
    for (Booking& booking : bookings) {
        if (booking.ticketId == ticketId && booking.active && booking.user == user) {
            booking.active = false;
            cancelHistory.push(booking);

            Event* event = events.findEvent(booking.eventId);
            string message = "Ticket #" + to_string(ticketId) + " cancelled. " +
                             to_string(booking.price) + " ETB refunded.";

            if (event != nullptr && !event->cancelled) {
                event->sold = max(0, event->sold - 1);
                event->revenue -= booking.price;
                event->seats.add(booking.seat);
                addOrder(user, "REFUND", event, booking.seat, booking.price, booking.ticketId);
                message += promoteNextWaiting(event, booking.seat);
            }
            return message;
        }
    }
    return "Ticket not found (or it does not belong to you).";
}

string undoLastCancellation(const string& user) {
    if (cancelHistory.empty()) return "Nothing to undo.";

    Booking last = cancelHistory.top();
    if (last.user != user) return "The most recent cancellation belongs to another user.";

    Event* event = events.findEvent(last.eventId);
    if (event == nullptr || event->cancelled) return "That event is no longer active.";
    if (!event->seats.has(last.seat)) return "Seat " + to_string(last.seat) + " was already taken.";

    cancelHistory.pop();
    event->seats.take(last.seat);
    for (Booking& booking : bookings) {
        if (booking.ticketId == last.ticketId) {
            booking.active = true;
            break;
        }
    }
    ++event->sold;
    event->revenue += last.price;
    addOrder(user, "UNDO", event, last.seat, last.price, last.ticketId);
    return "Undone! Ticket #" + to_string(last.ticketId) + " (seat " +
           to_string(last.seat) + ") is active again.";
}

string joinWaitlist(Event* event, const string& user) {
    if (event == nullptr || event->cancelled) return "Event not found or cancelled.";
    if (event->seats.count() > 0) return "Seats are still open - no waitlist needed.";
    if (inWaitlist(event, user) || event->vip.contains(user)) return "You are already on the waitlist.";

    if (currentVip) {
        event->vip.push(user, 2);
        return "Added to the VIP priority heap. Higher priority is served first.";
    }
    event->waitlist.push(user);
    return "Added to the FIFO waitlist. Position #" + to_string(event->waitlist.size()) + ".";
}

// =============== Display helpers ===============
void showEventList(const vector<Event*>& list) {
    if (list.empty()) {
        cout << "  No events to show.\n";
        return;
    }
    for (Event* event : list) {
        vector<int> open = event->seats.availableSeats();
        cout << "  #" << event->id << " " << event->name
             << " @ " << event->venue
             << " | " << event->price << " ETB"
             << " | left " << event->seats.count() << "/" << event->totalSeats
             << " | sold " << event->sold;
        if (event->cancelled) cout << " | CANCELLED";
        cout << "\n";

        if (!event->cancelled && !open.empty()) {
            cout << "     open:";
            for (size_t i = 0; i < open.size() && i < 12; ++i) cout << " " << open[i];
            if (open.size() > 12) cout << " ...";
            cout << "\n";
        }
        if (!event->cancelled && (event->waitlist.size() > 0 || event->vip.size() > 0)) {
            cout << "     waiting: FIFO " << event->waitlist.size()
                 << ", VIP " << event->vip.size() << "\n";
        }
    }
}

// =============== Account flows ===============
void registerFlow() {
    string username = lower(askText("New username:"));
    string password = askText("Password:");
    string confirm = askText("Confirm password:");

    if (username.empty() || username.size() > 20 || username.find(' ') != string::npos) {
        cout << "  Username must be 1-20 characters with no spaces.\n";
        return;
    }
    if (password.size() < 4) {
        cout << "  Password must be at least 4 characters.\n";
        return;
    }
    if (password != confirm) {
        cout << "  Passwords do not match.\n";
        return;
    }
    if (users.count(username) > 0) {
        cout << "  That username is already taken.\n";
        return;
    }

    users[username] = {password, false, false};
    currentUser = username;
    currentAdmin = false;
    currentVip = false;
    cout << "  Account created. Welcome, " << currentUser << "!\n";
}

void loginFlow() {
    string username = lower(askText("Username:"));
    string password = askText("Password:");
    auto it = users.find(username);
    if (it == users.end() || it->second.password != password) {
        cout << "  Wrong username or password.\n";
        return;
    }
    currentUser = username;
    currentAdmin = it->second.admin;
    currentVip = it->second.vip;
    cout << "  Welcome, " << currentUser << (currentAdmin ? " (Admin)" :
          (currentVip ? " (VIP)" : " (Customer)")) << "!\n";
}

void loginScreen() {
    while (currentUser.empty()) {
        cout << "\n========== EventPro ==========\n"
             << "Demo accounts: admin/admin123 | vip1/vip123 | user1/pass123\n"
             << "1) Log in\n"
             << "2) Register (Customer)\n"
             << "3) Quit\n";
        int choice = askNumber("Choose:");
        if (choice == 1) loginFlow();
        else if (choice == 2) registerFlow();
        else if (choice == 3) {
            cout << "Goodbye!\n";
            exit(0);
        } else {
            cout << "  Choose 1, 2 or 3.\n";
        }
    }
}

// =============== Main menu flows ===============
void listEventsScreen() {
    cout << "\nEvents:\n";
    showEventList(events.all(true));
    pause();
}

void searchByNameScreen() {
    string key = lower(askText("Name contains:"));
    vector<Event*> found;
    for (Event* event : events.all(true)) {
        if (lower(event->name).find(key) != string::npos) found.push_back(event);
    }
    cout << "  " << found.size() << " event(s) matched\n";
    showEventList(found);
    pause();
}

void sortEventsScreen() {
    cout << "\nSort by:\n"
         << "1) Price low to high\n"
         << "2) Price high to low\n"
         << "3) Tickets sold high to low\n";
    int key = askNumber("Choose:");
    if (key < 1 || key > 3) key = 1;
    vector<Event*> sorted = events.all(true);
    mergeSortEvents(sorted, key);
    cout << "  Sorted.\n";
    showEventList(sorted);
    pause();
}

void checkSeatScreen() {
    int id = askNumber("Event ID:");
    int seat = askNumber("Seat number:");
    cout << "  " << checkSeat(events.findEvent(id), seat) << "\n";
    pause();
}

void buyTicketScreen() {
    int id = askNumber("Event ID:");
    Event* event = events.findEvent(id);
    if (event == nullptr || event->cancelled) {
        cout << "  Event not found or cancelled.\n";
        pause();
        return;
    }

    int seat = askNumber("Seat number (0 = first free):");
    if (seat == 0) {
        vector<int> open = event->seats.availableSeats();
        if (open.empty()) {
            cout << "  Sold out. Try the waitlist.\n";
            pause();
            return;
        }
        seat = open[0];
    }
    if (!event->seats.has(seat)) {
        cout << "  Seat " << seat << " is not available.\n";
        pause();
        return;
    }

    cout << "  " << event->name << " | seat " << seat
         << " | total " << event->price << " ETB\n";
    if (yesNo("Confirm payment")) {
        cout << "  " << buyTicket(event, seat, currentUser) << "\n";
    } else {
        cout << "  Payment cancelled.\n";
    }
    pause();
}

void cancelTicketScreen() {
    int ticketId = askNumber("Ticket ID to cancel:");
    cout << "  " << cancelTicketById(ticketId, currentUser) << "\n";
    pause();
}

void undoScreen() {
    cout << "  " << undoLastCancellation(currentUser) << "\n";
    pause();
}

void joinWaitlistScreen() {
    int id = askNumber("Event ID:");
    cout << "  " << joinWaitlist(events.findEvent(id), currentUser) << "\n";
    pause();
}

void myTicketsScreen() {
    cout << "\nYour tickets:\n";
    bool any = false;
    for (const Booking& booking : bookings) {
        if (!booking.active || booking.user != currentUser) continue;
        any = true;
        Event* event = events.findEvent(booking.eventId);
        string name = (event != nullptr) ? event->name : ("Event #" + to_string(booking.eventId));
        cout << "  Ticket #" << booking.ticketId << " | " << name
             << " | seat " << booking.seat << " | " << booking.price << " ETB\n";
    }
    if (!any) cout << "  You have no active tickets.\n";
    cout << "  Cancellations available to undo: " << cancelHistory.size() << "\n";
    pause();
}

// =============== Admin flows ===============
void addEventScreen() {
    if (!requireAdmin()) return;
    int id = askNumber("New event ID:");
    string name = askText("Event name:");
    string venue = askText("Venue:");
    int seats = askNumber("Number of seats:");
    int price = askNumber("Price (ETB):");

    if (id <= 0 || name.empty() || venue.empty() || seats < 1 || price < 0) {
        cout << "  Invalid details. ID > 0, seats >= 1, price >= 0.\n";
    } else if (!events.addEvent(id, name, venue, seats, price)) {
        cout << "  An event with that ID already exists.\n";
    } else {
        cout << "  Event registered!\n";
    }
    pause();
}

void cancelEventScreen() {
    if (!requireAdmin()) return;
    int id = askNumber("Event ID to cancel:");
    Event* event = events.findEvent(id);
    if (event == nullptr || event->cancelled) {
        cout << "  Event not found or already cancelled.\n";
        pause();
        return;
    }
    if (!yesNo("Cancel this event and refund all tickets")) {
        cout << "  Cancelled operation.\n";
        pause();
        return;
    }

    event->cancelled = true;
    int refunded = 0;
    for (Booking& booking : bookings) {
        if (booking.active && booking.eventId == id) {
            booking.active = false;
            addOrder(booking.user, "REFUND", event, booking.seat, booking.price, booking.ticketId);
            ++refunded;
        }
    }
    while (!event->waitlist.empty()) event->waitlist.pop();
    event->vip.clear();
    event->sold = 0;
    event->revenue = 0.0;

    cout << "  Event cancelled. " << refunded << " ticket(s) refunded.\n";
    pause();
}

void salesReportScreen() {
    if (!requireAdmin()) return;
    cout << "\nSALES / ORDER REPORT\n";
    double sales = 0.0;
    double refunds = 0.0;

    if (orders.empty()) {
        cout << "  No orders yet.\n";
    }
    for (const Order& order : orders) {
        cout << "  " << order.time << " | " << order.user << " | " << order.action
             << " | event #" << order.eventId << " | seat " << order.seat
             << " | " << order.amount << " ETB | ticket #" << order.ticketId << "\n";
        if (order.action == "REFUND") refunds += order.amount;
        else sales += order.amount;
    }
    cout << "  Sales: " << sales << " ETB | Refunds: " << refunds
         << " ETB | Net: " << (sales - refunds) << " ETB\n";
    pause();
}

void topSellingScreen() {
    struct BySold {
        bool operator()(Event* a, Event* b) const { return a->sold < b->sold; }
    };

    priority_queue<Event*, vector<Event*>, BySold> heap;
    for (Event* event : events.all(true)) heap.push(event);

    cout << "\nTop selling events:\n";
    int rank = 1;
    while (!heap.empty() && rank <= 5) {
        Event* event = heap.top();
        heap.pop();
        cout << "  " << rank++ << ". " << event->name
             << " | sold " << event->sold << " | revenue " << event->revenue << " ETB\n";
    }
    if (rank == 1) cout << "  No active events.\n";
    pause();
}

void adminMenu() {
    while (true) {
        cout << "\n--- Admin panel (" << currentUser << ") ---\n"
             << "1) Add event (hash table)\n"
             << "2) Cancel event\n"
             << "3) Sales/order report\n"
             << "4) Top selling (max-heap)\n"
             << "0) Back\n";
        int choice = askNumber("Choose:");
        if (choice == 0) return;
        if (choice == 1) addEventScreen();
        else if (choice == 2) cancelEventScreen();
        else if (choice == 3) salesReportScreen();
        else if (choice == 4) topSellingScreen();
        else cout << "  Choose 0 to 4.\n";
    }
}

void mainMenu() {
    while (true) {
        cout << "\n--- EventPro (" << currentUser
             << (currentAdmin ? ", Admin" : (currentVip ? ", VIP" : "")) << ") ---\n"
             << "1) List events\n"
             << "2) Search by name\n"
             << "3) Sort by price / value\n"
             << "4) Check a seat (BST)\n"
             << "5) Buy a ticket\n"
             << "6) Cancel a ticket\n"
             << "7) Undo last cancellation (stack)\n"
             << "8) Join waitlist (FIFO / VIP heap)\n"
             << "9) My tickets\n"
             << "10) Admin panel\n"
             << "0) Log out\n";
        int choice = askNumber("Choose:");

        if (choice == 0) {
            cout << "  Logged out.\n";
            currentUser.clear();
            currentAdmin = false;
            currentVip = false;
            return;
        }
        if (choice == 1) listEventsScreen();
        else if (choice == 2) searchByNameScreen();
        else if (choice == 3) sortEventsScreen();
        else if (choice == 4) checkSeatScreen();
        else if (choice == 5) buyTicketScreen();
        else if (choice == 6) cancelTicketScreen();
        else if (choice == 7) undoScreen();
        else if (choice == 8) joinWaitlistScreen();
        else if (choice == 9) myTicketsScreen();
        else if (choice == 10) adminMenu();
        else cout << "  Choose 0 to 10.\n";
    }
}

int main() {
    events.addEvent(101, "Rock Concert", "City Arena", 12, 50);
    events.addEvent(102, "Football Final", "National Stadium", 4, 30);

    while (true) {
        loginScreen();
        mainMenu();
    }
}
