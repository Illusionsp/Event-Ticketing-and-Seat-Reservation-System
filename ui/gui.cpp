// EventPro - Event Ticketing & Seat Reservation System (C++17 + X11 GUI)
//
// Files:
//   - algorithms/EventHashTable.h : 1. Hash table with chaining for events
//   - algorithms/SeatTree.h       : 2. BST of seats
//   - algorithms/WaitlistQueue.h  : 3. FIFO waitlist queue
//   - algorithms/UndoStack.h      : 4. LIFO undo stack
//   - algorithms/MergeSort.h      : 5. Merge sort by price
//   - ui/core.h                   : other concepts (accounts, pricing, orders, shared state)
//   - ui/gui.cpp                  : GUI concepts (X11 window, drawing, buttons, fields, screens) + main()

#include "core.h"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <functional>
#include <cstdlib>

// =============== GUI colours ===============
unsigned long colBg, colCard, colNavy, colAccent, colAccentDark, colMuted,
              colDanger, colBorder, colWhite, colRowAlt, colHover, colSelected;

// =============== X11 state ===============
Display* dpy = nullptr;
int xscreen = 0;
Window win = 0;
GC gc = nullptr;
Pixmap buffer = 0;
int bufferW = 0, bufferH = 0;
int winW = 1040, winH = 760;
int mouseX = 0, mouseY = 0;
Atom wmDelete;
bool running = true;
XFontStruct* fontNormal = nullptr;
XFontStruct* fontBold = nullptr;
XFontStruct* fontTitle = nullptr;
XFontStruct* fontSmall = nullptr;
XFontStruct* fontSmallBold = nullptr;

// =============== Screens & actions ===============
enum ScreenId {
    SCR_LOGIN_HOME, SCR_LOGIN_FORM, SCR_REGISTER_FORM,
    SCR_MAIN, SCR_LIST_EVENTS, SCR_SEARCH, SCR_SORT,
    SCR_BOOKINGS, SCR_BOOK_SELECT, SCR_BOOK_FORM, SCR_WAITLIST_OFFER,
    SCR_CHECKOUT, SCR_ETICKET, SCR_CANCEL_SELECT, SCR_CANCEL_FORM,
    SCR_CONFIRM_CANCEL, SCR_UNDO_MENU, SCR_MY_TICKETS, SCR_WAITLISTS,
    SCR_ADMIN, SCR_ADD_EVENT, SCR_CANCEL_EVENT_SELECT,
    SCR_CONFIRM_CANCEL_EVENT, SCR_REPORT
};

enum Action {
    ACT_NONE,
    ACT_SHOW_LOGIN_FORM, ACT_SHOW_REGISTER_FORM, ACT_LOGIN_HOME, ACT_DO_LOGIN, ACT_DO_REGISTER,
    ACT_MAIN, ACT_LOGOUT, ACT_EXIT,
    ACT_LIST_EVENTS, ACT_SEARCH, ACT_DO_SEARCH, ACT_CLEAR_SEARCH, ACT_SORT,
    ACT_BOOKINGS, ACT_BOOK_SELECT, ACT_SELECT_EVENT_BOOK, ACT_BOOK_CONTINUE,
    ACT_CANCEL_SELECT, ACT_SELECT_EVENT_CANCEL, ACT_CANCEL_CONFIRM, ACT_DO_CANCEL,
    ACT_UNDO_MENU, ACT_DO_UNDO, ACT_MY_TICKETS, ACT_WAITLISTS, ACT_LEAVE_WAITLIST,
    ACT_ADMIN, ACT_ADD_EVENT, ACT_SAVE_EVENT, ACT_CANCEL_EVENT_SELECT,
    ACT_SELECT_EVENT_CANCEL_EVENT, ACT_DO_CANCEL_EVENT,
    ACT_REPORT, ACT_APPLY_REPORT,
    ACT_CHOOSE_SEAT, ACT_CHOOSE_PAY, ACT_PAY, ACT_CANCEL_PAYMENT,
    ACT_JOIN_WAITLIST, ACT_NO_WAITLIST, ACT_ETICKET_OK, ACT_ROW
};

// =============== ScreenId state ===============
ScreenId screen = SCR_LOGIN_HOME;
string selectedRowId;
int scrollOffset = 0;

string loginUserText, loginPassText;
string regUserText, regPassText;
string searchQuery;
string bookingSeatText = "0";
int bookingEventId = 0;
int checkoutEventId = 0, checkoutSeat = 0, payMethod = 1;
int eticketEventId = 0, eticketSeat = 0;
int cancelEventId = 0, cancelSeat = 0;
int pendingCancelEventId = 0, pendingCancelSeat = 0;
int waitlistEventId = 0;
string addName, addVenue, addCategory, addDate = "2026-04-01", addPrice = "500", addSeats = "20";
string reportEventIdText = "0", reportUserText, reportActionText, reportFromText, reportToText;

struct Rect {
    int x, y, w, h;
};

struct ClickHit {
    int x, y, w, h;
    Action action;
    string data;
};

struct FieldHit {
    int x, y, w, h;
    string* value;
    int maxLen;
};

vector<ClickHit> clickHits;
vector<FieldHit> fieldHits;
string* focusedField = nullptr;

bool hasMessage = false;
string messageTitle, messageText;
function<void()> messageAfter;
Rect modalOkRect;

// Forward declarations
void render();
void renderScreen();
void gotoScreen(ScreenId next);
void handleAction(Action action, const string& data);
void showMessage(const string& title, const string& text, function<void()> after = nullptr);
void dismissMessage();
void triggerDefaultAction();
void beginBooking(int eventId);
string trimText(const string& text);
int parseWhole(const string& raw, int low, int high);

// =============== Colour & font setup ===============
unsigned long allocHex(const char* hex) {
    XColor color;
    Colormap cmap = DefaultColormap(dpy, xscreen);
    XParseColor(dpy, cmap, hex, &color);
    XAllocColor(dpy, cmap, &color);
    return color.pixel;
}

void initColors() {
    colBg = allocHex("#eef1f7");
    colCard = allocHex("#ffffff");
    colNavy = allocHex("#1f2a44");
    colAccent = allocHex("#2f6fed");
    colAccentDark = allocHex("#2559c9");
    colMuted = allocHex("#5b6475");
    colDanger = allocHex("#c0392b");
    colBorder = allocHex("#d7dce5");
    colWhite = allocHex("#ffffff");
    colRowAlt = allocHex("#f4f6fa");
    colHover = allocHex("#dbe6ff");
    colSelected = allocHex("#2f6fed");
}

XFontStruct* loadFont(const char* name, const char* fallback) {
    XFontStruct* f = XLoadQueryFont(dpy, name);
    if (f == nullptr) f = XLoadQueryFont(dpy, fallback);
    return f;
}

void createBuffer() {
    if (buffer != 0) XFreePixmap(dpy, buffer);
    buffer = XCreatePixmap(dpy, win, winW, winH, DefaultDepth(dpy, xscreen));
    bufferW = winW;
    bufferH = winH;
}

// =============== Drawing helpers ===============
void setColor(unsigned long color) {
    XSetForeground(dpy, gc, color);
}

void fillRect(int x, int y, int w, int h, unsigned long color) {
    if (w <= 0 || h <= 0) return;
    setColor(color);
    XFillRectangle(dpy, buffer, gc, x, y, w, h);
}

int textWidth(XFontStruct* font, const string& text) {
    return XTextWidth(font, text.c_str(), (int)text.size());
}

void drawText(int x, int baselineY, const string& text, unsigned long color,
              XFontStruct* font = nullptr) {
    if (font == nullptr) font = fontNormal;
    setColor(color);
    XSetFont(dpy, gc, font->fid);
    XDrawString(dpy, buffer, gc, x, baselineY, text.c_str(), (int)text.size());
}

void drawTextCentered(int x, int y, int w, int h, const string& text, unsigned long color,
                      XFontStruct* font = nullptr) {
    if (font == nullptr) font = fontNormal;
    int tw = textWidth(font, text);
    int th = font->ascent + font->descent;
    drawText(x + (w - tw) / 2, y + (h - th) / 2 + font->ascent, text, color, font);
}

string fitText(const string& text, XFontStruct* font, int maxWidth) {
    if (maxWidth <= 0) return "";
    if (textWidth(font, text) <= maxWidth) return text;
    string shortened = text;
    while (shortened.size() > 1 &&
           textWidth(font, shortened + "...") > maxWidth) {
        shortened.pop_back();
    }
    return shortened + "...";
}

vector<string> wrapText(const string& text, XFontStruct* font, int maxWidth) {
    vector<string> lines;
    size_t start = 0;
    while (start <= text.size()) {
        size_t newline = text.find('\n', start);
        string paragraph = text.substr(start, newline == string::npos ? string::npos : newline - start);
        if (paragraph.empty()) {
            lines.push_back("");
        } else {
            size_t i = 0;
            while (i < paragraph.size()) {
                size_t j = i;
                size_t lastSpace = i;
                while (j < paragraph.size() &&
                       textWidth(font, paragraph.substr(i, j - i + 1)) <= maxWidth) {
                    if (paragraph[j] == ' ') lastSpace = j;
                    j++;
                }
                if (j >= paragraph.size()) {
                    lines.push_back(paragraph.substr(i));
                    break;
                }
                if (j == i) j = i + 1;
                size_t cut = (lastSpace > i) ? lastSpace : j;
                lines.push_back(paragraph.substr(i, cut - i));
                i = cut;
                while (i < paragraph.size() && paragraph[i] == ' ') i++;
            }
        }
        if (newline == string::npos) break;
        start = newline + 1;
    }
    return lines;
}

int drawWrappedText(int x, int yBaseline, int maxWidth, const string& text,
                    unsigned long color, XFontStruct* font = nullptr) {
    if (font == nullptr) font = fontNormal;
    int lineHeight = font->ascent + font->descent + 5;
    for (const string& line : wrapText(text, font, maxWidth)) {
        drawText(x, yBaseline, line, color, font);
        yBaseline += lineHeight;
    }
    return yBaseline;
}

void drawCard(int x, int y, int w, int h) {
    fillRect(x, y, w, h, colBorder);
    fillRect(x + 1, y + 1, w - 2, h - 2, colCard);
}

void drawButton(int x, int y, int w, int h, const string& label, Action action,
                const string& data = "", bool primary = true, bool disabled = false) {
    bool hover = !disabled && mouseX >= x && mouseX < x + w && mouseY >= y && mouseY < y + h;
    unsigned long bg, fg;
    if (disabled) {
        bg = colRowAlt;
        fg = colMuted;
    } else if (primary) {
        bg = hover ? colAccentDark : colAccent;
        fg = colWhite;
    } else {
        bg = hover ? colHover : colRowAlt;
        fg = colNavy;
    }
    fillRect(x, y, w, h, bg);
    if (!primary && !disabled) {
        fillRect(x, y, w, 1, colBorder);
        fillRect(x, y + h - 1, w, 1, colBorder);
        fillRect(x, y, 1, h, colBorder);
        fillRect(x + w - 1, y, 1, h, colBorder);
    }
    drawTextCentered(x, y, w, h, label, fg, fontBold);
    if (!disabled) clickHits.push_back({x, y, w, h, action, data});
}

void drawBigCard(int x, int y, int w, int h, const string& label, const string& description,
                 Action action) {
    bool hover = mouseX >= x && mouseX < x + w && mouseY >= y && mouseY < y + h;
    drawCard(x, y, w, h);
    if (hover) fillRect(x + 1, y + 1, w - 2, h - 2, colHover);
    drawText(x + 20, y + 33, fitText(label, fontBold, w - 40), colNavy, fontBold);
    drawText(x + 20, y + 57, fitText(description, fontNormal, w - 40), colMuted, fontNormal);
    clickHits.push_back({x, y, w, h, action, ""});
}

void drawField(int x, int y, int w, const string& label, string* value, int maxLen,
               bool mask = false) {
    drawText(x, y + 14, label, colNavy, fontNormal);
    int top = y + 22;
    int h = 34;
    bool focused = (focusedField == value);
    fillRect(x, top, w, h, focused ? colAccent : colBorder);
    fillRect(x + 1, top + 1, w - 2, h - 2, colWhite);
    string shown = *value;
    if (mask) shown = string(shown.size(), '*');
    shown = fitText(shown, fontNormal, w - 20);
    int baseline = top + (h - (fontNormal->ascent + fontNormal->descent)) / 2 + fontNormal->ascent;
    drawText(x + 10, baseline, shown, colNavy, fontNormal);
    if (focused) {
        int cursorX = x + 10 + textWidth(fontNormal, shown) + 1;
        fillRect(cursorX, top + 7, 2, h - 14, colAccent);
    }
    fieldHits.push_back({x, top, w, h, value, maxLen});
}

void drawInlineField(int x, int y, int w, const string& label, string* value, int maxLen) {
    drawField(x, y, w, label, value, maxLen);
}

void drawTable(int x, int y, int width, const vector<string>& headers,
               const vector<int>& widths, const vector<vector<string>>& rows,
               const vector<string>& keys, const string& selectedKey, int visibleRows,
               const string& emptyText = "(no events to show)",
               XFontStruct* cellFont = nullptr, XFontStruct* headerFont = nullptr) {
    if (cellFont == nullptr) cellFont = fontNormal;
    if (headerFont == nullptr) headerFont = fontBold;
    int headerH = 30;
    int rowH = 28;
    int totalH = headerH + visibleRows * rowH;
    fillRect(x - 1, y - 1, width + 2, totalH + 2, colBorder);
    fillRect(x, y, width, totalH, colWhite);
    fillRect(x, y, width, headerH, colRowAlt);
    int colX = x;
    for (size_t c = 0; c < headers.size(); c++) {
        int cw = widths[c];
        drawText(colX + 8, y + (headerH - (headerFont->ascent + headerFont->descent)) / 2 + headerFont->ascent,
                 fitText(headers[c], headerFont, cw - 12), colNavy, headerFont);
        colX += cw;
    }
    fillRect(x, y + headerH - 1, width, 1, colBorder);

    int total = (int)rows.size();
    int maxScroll = max(0, total - visibleRows);
    if (scrollOffset > maxScroll) scrollOffset = maxScroll;
    if (scrollOffset < 0) scrollOffset = 0;

    if (total == 0) {
        drawText(x + 16, y + headerH + 22, emptyText, colMuted, cellFont);
        return;
    }

    int end = min(total, scrollOffset + visibleRows);
    for (int index = scrollOffset; index < end; index++) {
        int rowIndex = index - scrollOffset;
        int ry = y + headerH + rowIndex * rowH;
        bool selected = !keys[index].empty() && keys[index] == selectedKey;
        bool hover = !keys[index].empty() && mouseX >= x && mouseX < x + width &&
                     mouseY >= ry && mouseY < ry + rowH;
        unsigned long bg = colWhite;
        unsigned long fg = colNavy;
        if (index % 2 == 1) bg = colRowAlt;
        if (hover) bg = colHover;
        if (selected) {
            bg = colSelected;
            fg = colWhite;
        }
        fillRect(x + 1, ry, width - 2, rowH, bg);
        if (rowIndex > 0) fillRect(x + 1, ry, width - 2, 1, colBorder);
        int cx = x;
        for (size_t c = 0; c < rows[index].size() && c < widths.size(); c++) {
            int cw = widths[c];
            drawText(cx + 8,
                     ry + (rowH - (cellFont->ascent + cellFont->descent)) / 2 + cellFont->ascent,
                     fitText(rows[index][c], cellFont, cw - 12), fg, cellFont);
            cx += cw;
        }
        if (!keys[index].empty()) {
            clickHits.push_back({x + 1, ry, width - 2, rowH, ACT_ROW, keys[index]});
        }
    }
}

int drawPageHeader(const string& title, const string& subtitle, bool showBack,
                   const string& backLabel, Action backAction) {
    int titleX = 40;
    if (showBack) {
        drawButton(36, 82, 134, 34, "< " + backLabel, backAction, "", false);
        titleX = 188;
    }
    drawText(titleX, 106, title, colNavy, fontTitle);
    drawText(titleX, 130, subtitle, colMuted, fontNormal);
    return 156;
}

void drawEventTable(const vector<Event*>& eventList, int y, int visibleRows,
                    bool selectable) {
    vector<string> headers = {"ID", "Name", "Category", "Date", "Venue", "Price", "Free", "Status"};
    vector<int> widths = {48, 185, 105, 105, 155, 115, 75, 132};
    vector<vector<string>> rows;
    vector<string> keys;
    for (const Event* event : eventList) {
        string status = "OPEN";
        if (event->isCancelled) status = "CANCELLED";
        else if (event->seats.isSoldOut()) status = "SOLD OUT";
        string freeSeats = to_string(event->seats.countAvailable()) + "/" +
                           to_string(event->totalSeats);
        rows.push_back({to_string(event->id), event->name, event->category, event->date,
                        event->venue, formatMoney(event->price), freeSeats, status});
        keys.push_back(selectable ? to_string(event->id) : "");
    }
    drawTable(48, y, 920, headers, widths, rows, keys, selectedRowId, visibleRows);
}

// =============== Message modal ===============
void showMessage(const string& title, const string& text, function<void()> after) {
    hasMessage = true;
    messageTitle = title;
    messageText = text;
    messageAfter = after;
    focusedField = nullptr;
    render();
}

void dismissMessage() {
    hasMessage = false;
    function<void()> after = messageAfter;
    messageAfter = nullptr;
    if (after) after();
    else render();
}

void drawMessageModal() {
    int boxW = 540;
    int textMax = boxW - 56;
    vector<string> lines = wrapText(messageText, fontNormal, textMax);
    int lineH = fontNormal->ascent + fontNormal->descent + 5;
    int boxH = 106 + (int)lines.size() * lineH + 26;
    int x = (winW - boxW) / 2;
    int y = (winH - boxH) / 2;
    fillRect(x - 3, y - 3, boxW + 6, boxH + 6, colNavy);
    fillRect(x, y, boxW, boxH, colCard);
    drawText(x + 28, y + 42, messageTitle, colNavy, fontTitle);
    fillRect(x + 28, y + 54, boxW - 56, 1, colBorder);
    int baseline = y + 84;
    for (const string& line : lines) {
        drawText(x + 28, baseline, line, colNavy, fontNormal);
        baseline += lineH;
    }
    int okW = 100, okH = 36;
    modalOkRect = {x + boxW - 28 - okW, y + boxH - 24 - okH, okW, okH};
    bool hover = mouseX >= modalOkRect.x && mouseX < modalOkRect.x + modalOkRect.w &&
                 mouseY >= modalOkRect.y && mouseY < modalOkRect.y + modalOkRect.h;
    fillRect(modalOkRect.x, modalOkRect.y, okW, okH, hover ? colAccentDark : colAccent);
    drawTextCentered(modalOkRect.x, modalOkRect.y, okW, okH, "OK", colWhite, fontBold);
}

// =============== Shared rendering ===============
void drawHeader() {
    fillRect(0, 0, winW, 64, colNavy);
    drawText(24, 40, "EventPro", colWhite, fontTitle);
    drawText(142, 38, "Event Ticketing & Seat Reservation System", allocHex("#b9c4dd"), fontNormal);
    if (isLoggedIn()) {
        string role = isAdmin() ? " [ADMIN]" : "";
        string info = currentUser + role + "  |  Events: " + to_string(events.size());
        int lw = 86, lh = 32, lx = winW - 24 - lw, ly = 16;
        int tw = textWidth(fontBold, info);
        drawText(lx - 14 - tw, ly + 21, info, colWhite, fontBold);
        drawButton(lx, ly, lw, lh, "Logout", ACT_LOGOUT, "", false);
    } else {
        string info = "Guest  |  Events: " + to_string(events.size());
        int tw = textWidth(fontBold, info);
        drawText(winW - 24 - tw, 38, info, colWhite, fontBold);
    }
}

void render() {
    if (buffer == 0 || bufferW != winW || bufferH != winH) createBuffer();
    clickHits.clear();
    fieldHits.clear();
    fillRect(0, 0, winW, winH, colBg);
    drawHeader();
    renderScreen();
    if (hasMessage) drawMessageModal();
    XCopyArea(dpy, buffer, win, gc, 0, 0, winW, winH, 0, 0);
    XFlush(dpy);
}

void gotoScreen(ScreenId next) {
    screen = next;
    focusedField = nullptr;
    scrollOffset = 0;
    selectedRowId = "";
    render();
}

string trimText(const string& text) {
    size_t first = text.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";
    size_t last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

int parseWhole(const string& raw, int low, int high) {
    string text = trimText(raw);
    if (text.empty()) return -1;
    try {
        size_t used = 0;
        int value = stoi(text, &used);
        if (used == text.size() && value >= low && value <= high) return value;
    } catch (...) {
    }
    return -1;
}

// =============== Login / register screens ===============
void renderLoginHome() {
    int w = 620, h = 330;
    int x = (winW - w) / 2, y = 170;
    drawCard(x, y, w, h);
    fillRect(x + 1, y + 1, w - 2, 86, colNavy);
    drawTextCentered(x, y + 16, w, 30, "EVENT TICKETING & SEAT RESERVATION SYSTEM", colWhite, fontTitle);
    drawTextCentered(x, y + 48, w, 24, "EventPro  -  SWEG 3103 Data Structures", allocHex("#b9c4dd"), fontNormal);
    drawText(x + 36, y + 140, "Login / Register", colNavy, fontTitle);
    drawText(x + 36, y + 166, "Sign in or create an account to book tickets.", colMuted, fontNormal);
    drawButton(x + 36, y + 196, 200, 46, "Login", ACT_SHOW_LOGIN_FORM);
    drawButton(x + 252, y + 196, 200, 46, "Register", ACT_SHOW_REGISTER_FORM, "", false);
    drawText(x + 36, y + 290, "Demo accounts: admin/admin123  user1/pass123  user2/pass123", colMuted, fontNormal);
}

void renderLoginForm() {
    int top = drawPageHeader("Login", "Enter your username and password.", false, "", ACT_NONE);
    int x = 300, y = top + 24, w = 440, h = 310;
    drawCard(x, y, w, h);
    drawField(x + 36, y + 26, w - 72, "Username", &loginUserText, 30);
    drawField(x + 36, y + 94, w - 72, "Password", &loginPassText, 30, true);
    drawButton(x + 36, y + 180, 150, 42, "Login", ACT_DO_LOGIN);
    drawButton(x + 200, y + 180, 110, 42, "Back", ACT_LOGIN_HOME, "", false);
    drawText(x + 36, y + 258, "Demo: admin/admin123  user1/pass123  user2/pass123", colMuted, fontNormal);
}

void renderRegisterForm() {
    int top = drawPageHeader("Register", "Create a new EventPro account.", false, "", ACT_NONE);
    int x = 280, y = top + 24, w = 480, h = 280;
    drawCard(x, y, w, h);
    drawField(x + 36, y + 26, w - 72, "Username", &regUserText, 30);
    drawField(x + 36, y + 94, w - 72, "Password", &regPassText, 30, true);
    drawButton(x + 36, y + 180, 160, 42, "Register", ACT_DO_REGISTER);
    drawButton(x + 210, y + 180, 110, 42, "Back", ACT_LOGIN_HOME, "", false);
    drawText(x + 36, y + 250, "Pick a username and password, then start booking.", colMuted, fontNormal);
}

// =============== Main menu & event lists ===============
void renderMainMenu() {
    string role = isAdmin() ? " [ADMIN]" : "";
    int top = drawPageHeader("Main Menu", "Welcome, " + currentUser + role + "!", false, "", ACT_NONE);
    struct Item { string label; string desc; Action action; };
    vector<Item> items = {
        {"List all events", "Every event and its free seats", ACT_LIST_EVENTS},
        {"Search by name", "Find events by name", ACT_SEARCH},
        {"Sort by price", "Cheapest first with merge sort", ACT_SORT},
        {"My bookings", "Book, tickets, waitlists", ACT_BOOKINGS},
        {"Admin panel", isAdmin() ? "Events, sales reports" : "Events, sales reports (admin only)", ACT_ADMIN},
        {"Logout", "Sign out and return to login", ACT_LOGOUT},
        {"Exit", "Close EventPro", ACT_EXIT}
    };
    int gap = 18;
    int cardW = (winW - 72 - gap) / 2;
    int cardH = 82;
    for (size_t i = 0; i < items.size(); i++) {
        int col = (int)i % 2;
        int row = (int)i / 2;
        int x = 36 + col * (cardW + gap);
        int y = top + 6 + row * (cardH + 14);
        drawBigCard(x, y, cardW, cardH, "[" + to_string(i + 1) + "]  " + items[i].label,
                    items[i].desc, items[i].action);
    }
}

void renderListEvents() {
    drawPageHeader("All Events", "Events stored in the hash table (separate chaining).",
                   true, "Main Menu", ACT_MAIN);
    string chainText = "Hash table: " + to_string(events.size()) + " events, chain lengths [" +
                       joinNumbers(events.getChainLengths()) + "]";
    drawText(48, 168, chainText, colMuted, fontNormal);
    drawEventTable(events.getAllEvents(), 182, 12, false);
}

void renderSearch() {
    drawPageHeader("Search Events", "Find events by name.", true, "Main Menu", ACT_MAIN);
    drawText(48, 176, "Event name:", colNavy, fontNormal);
    drawField(160, 148, 330, " ", &searchQuery, 60);
    drawButton(504, 170, 110, 34, "Search", ACT_DO_SEARCH);
    drawButton(624, 170, 90, 34, "Clear", ACT_CLEAR_SEARCH, "", false);
    string query = searchQuery;
    for (char& ch : query) ch = (char)tolower((unsigned char)ch);
    vector<Event*> matches;
    for (Event* event : events.getAllEvents()) {
        string name = event->name;
        for (char& ch : name) ch = (char)tolower((unsigned char)ch);
        if (name.find(query) != string::npos) matches.push_back(event);
    }
    drawText(48, 234, to_string(matches.size()) + " event(s) matched.", colNavy, fontBold);
    drawEventTable(matches, 248, 11, false);
}

void renderSort() {
    drawPageHeader("Events Sorted by Price", "Sorted by price (cheapest first) with merge sort.",
                   true, "Main Menu", ACT_MAIN);
    vector<Event*> sorted = events.getAllEvents();
    if (sorted.size() > 1) mergeSortByPrice(sorted, 0, (int)sorted.size() - 1);
    drawEventTable(sorted, 182, 12, false);
}

void renderBookingsMenu() {
    drawPageHeader("My Bookings", "Book seats, manage tickets and waitlists.",
                   false, "", ACT_NONE);
    struct Item { string label; string desc; Action action; };
    vector<Item> items = {
        {"[1] Book a seat", "Pick a seat, pay, get a ticket", ACT_BOOK_SELECT},
        {"[2] Cancel a ticket", "Get a refund for a seat", ACT_CANCEL_SELECT},
        {"[3] Undo last cancel", "Take back your last cancel", ACT_UNDO_MENU},
        {"[4] My tickets", "Your seats and ticket codes", ACT_MY_TICKETS},
        {"[5] My waitlists", "See or leave a waiting line", ACT_WAITLISTS}
    };
    int gap = 16;
    int cardW = (winW - 72 - 2 * gap) / 3;
    int cardH = 84;
    for (size_t i = 0; i < items.size(); i++) {
        int col = (int)i % 3;
        int row = (int)i / 3;
        int x = 36 + col * (cardW + gap);
        int y = 170 + row * (cardH + 14);
        drawBigCard(x, y, cardW, cardH, items[i].label, items[i].desc, items[i].action);
    }
    drawButton(36, 372, 190, 40, "Back to Main Menu", ACT_MAIN, "", false);
}

// =============== Booking & payment screens ===============
Event* currentBookingEvent() {
    return events.findEvent(bookingEventId);
}

void renderBookSelect() {
    drawPageHeader("Book a Seat", "Choose an event to book.", true, "My Bookings", ACT_BOOKINGS);
    drawText(48, 170, "Select an event, then press Select Event.", colMuted, fontNormal);
    drawEventTable(events.getAllEvents(), 184, 11, true);
    drawButton(48, 524, 150, 38, "Select Event", ACT_SELECT_EVENT_BOOK);
}

void renderWaitlistOffer() {
    Event* event = events.findEvent(waitlistEventId);
    string name = event != nullptr ? event->name : "Event";
    drawPageHeader("Waitlist", name + " is SOLD OUT.", true, "Events", ACT_BOOK_SELECT);
    int x = 200, y = 200, w = 640, h = 210;
    drawCard(x, y, w, h);
    drawText(x + 32, y + 52, name + " is SOLD OUT.", colNavy, fontTitle);
    drawText(x + 32, y + 92, "Join the waitlist for this event?", colNavy, fontNormal);
    drawText(x + 32, y + 120, "You will be moved to the front of the line in arrival order (FIFO).", colMuted, fontNormal);
    drawButton(x + 32, y + 146, 170, 40, "Join Waitlist", ACT_JOIN_WAITLIST);
    drawButton(x + 218, y + 146, 130, 40, "No Thanks", ACT_NO_WAITLIST, "", false);
}

void renderBookForm() {
    Event* event = currentBookingEvent();
    if (event == nullptr) { drawPageHeader("Book a Seat", "Event not found.", true, "Events", ACT_BOOK_SELECT); return; }
    int top = drawPageHeader("Book a Seat - " + event->name,
                             event->date + "  |  " + event->venue + "  |  " + event->category,
                             true, "Events", ACT_BOOK_SELECT);
    int x = 36, y = top + 10, w = winW - 72, h = 360;
    drawCard(x, y, w, h);
    int cy = y + 36;
    cy = drawWrappedText(x + 28, cy, w - 56,
                         "Free seats: " + joinNumbers(event->seats.getAvailableSeats()),
                         colNavy, fontNormal);
    string pricing = "Front seats 1-" + to_string(frontSeatCount(event)) + ": " +
                     formatMoney(event->price * 1.5) + " each. Other seats: " +
                     formatMoney(event->price) + " each.";
    cy = drawWrappedText(x + 28, cy + 4, w - 56, pricing, colMuted, fontNormal);
    int fieldY = max(cy + 4, y + 120);
    drawField(x + 28, fieldY, 300, "Seat number (0 = first free seat)",
              &bookingSeatText, 6);
    drawButton(x + 28, fieldY + 76, 200, 42, "Continue to Payment", ACT_BOOK_CONTINUE);
    drawButton(x + 244, fieldY + 76, 130, 42, "Back", ACT_BOOK_SELECT, "", false);
}

void renderCheckout() {
    Event* event = events.findEvent(checkoutEventId);
    if (event == nullptr) { drawPageHeader("Checkout", "Event not found.", false, "", ACT_NONE); return; }
    int top = drawPageHeader("Checkout - " + event->name,
                             "Confirm your seat and choose a payment method.",
                             true, "Cancel", ACT_CANCEL_PAYMENT);
    int x = 110, y = top + 18, w = winW - 220, h = 420;
    drawCard(x, y, w, h);
    drawText(x + 32, y + 48, "Seat " + to_string(checkoutSeat) + "  (" +
             tierName(event, checkoutSeat) + ")   " +
             formatMoney(seatPrice(event, checkoutSeat)), colNavy, fontNormal);
    drawText(x + 32, y + 80, "TOTAL: " + formatMoney(seatPrice(event, checkoutSeat)), colNavy, fontTitle);
    fillRect(x + 32, y + 96, w - 64, 1, colBorder);
    const char* options[3] = {"1. Telebirr (simulated)", "2. CBE Birr (simulated)",
                              "3. Bank card (simulated)"};
    for (int i = 0; i < 3; i++) {
        int oy = y + 114 + i * 48;
        bool chosen = (payMethod == i + 1);
        bool hover = mouseX >= x + 32 && mouseX < x + w - 32 && mouseY >= oy && mouseY < oy + 38;
        unsigned long bg = chosen ? colHover : (hover ? colRowAlt : colCard);
        fillRect(x + 32, oy, w - 64, 38, chosen ? colAccent : colBorder);
        fillRect(x + 33, oy + 1, w - 66, 36, bg);
        drawText(x + 52, oy + 25, options[i], chosen ? colAccentDark : colNavy, fontBold);
        clickHits.push_back({x + 32, oy, w - 64, 38, ACT_CHOOSE_PAY, to_string(i + 1)});
    }
    drawButton(x + 32, y + h - 62, 150, 42, "Pay", ACT_PAY);
    drawButton(x + 198, y + h - 62, 170, 42, "Cancel Payment", ACT_CANCEL_PAYMENT, "", false);
}

void renderETicket() {
    Event* event = events.findEvent(eticketEventId);
    if (event == nullptr) { drawPageHeader("E-Ticket", "Event not found.", false, "", ACT_NONE); return; }
    drawPageHeader("E-Ticket", "Keep this ticket code for entry.", false, "", ACT_NONE);
    int x = 170, y = 170, w = winW - 340, h = 360;
    drawCard(x, y, w, h);
    fillRect(x + 1, y + 1, w - 2, 58, colNavy);
    drawText(x + 32, y + 38, "E-TICKET", colWhite, fontTitle);
    struct Row { string label; string value; };
    vector<Row> rows = {
        {"Event", event->name},
        {"Date / Venue", event->date + ", " + event->venue},
        {"Seat", to_string(eticketSeat) + " (" + tierName(event, eticketSeat) + ")"},
        {"Price", formatMoney(seatPrice(event, eticketSeat))},
        {"Holder", currentUser},
        {"Ticket code", ticketRef(event, eticketSeat, currentUser)}
    };
    int ry = y + 96;
    for (const Row& row : rows) {
        drawText(x + 32, ry, row.label, colMuted, fontNormal);
        drawText(x + 190, ry, fitText(row.value, fontBold, w - 220), colNavy, fontBold);
        ry += 32;
    }
    drawButton(x + w - 142, y + h - 58, 110, 38, "OK", ACT_ETICKET_OK);
}

// =============== Cancel, undo, tickets, waitlists ===============
void renderCancelSelect() {
    drawPageHeader("Cancel a Ticket", "Choose an event to cancel a seat for.",
                   true, "My Bookings", ACT_BOOKINGS);
    drawText(48, 170, "Select an event, then press Select Event.", colMuted, fontNormal);
    drawEventTable(events.getAllEvents(), 184, 11, true);
    drawButton(48, 524, 150, 38, "Select Event", ACT_SELECT_EVENT_CANCEL);
}

void renderCancelForm() {
    Event* event = events.findEvent(cancelEventId);
    if (event == nullptr) {
        drawPageHeader("Cancel a Ticket", "Event not found.", true, "Events", ACT_CANCEL_SELECT);
        return;
    }
    drawPageHeader("Cancel a Ticket - " + event->name,
                   event->date + "  |  " + event->venue,
                   true, "Events", ACT_CANCEL_SELECT);
    vector<int> mySeats = event->seats.getSeatsOwnedBy(currentUser);
    vector<string> headers = {"Seat", "Tier", "Refund"};
    vector<int> widths = {120, 200, 220};
    vector<vector<string>> rows;
    vector<string> keys;
    for (int seat : mySeats) {
        rows.push_back({to_string(seat), tierName(event, seat), formatMoney(seatPrice(event, seat))});
        keys.push_back(to_string(seat));
    }
    drawText(48, 170, "Your seats: " + joinNumbers(mySeats), colNavy, fontBold);
    drawTable(48, 184, 540, headers, widths, rows, keys, to_string(cancelSeat), 6);
    drawButton(48, 380, 150, 40, "Cancel Seat", ACT_CANCEL_CONFIRM);
    drawButton(214, 380, 130, 40, "Back", ACT_BOOKINGS, "", false);
}

void renderConfirmCancel() {
    Event* event = events.findEvent(pendingCancelEventId);
    if (event == nullptr) {
        drawPageHeader("Cancel a Ticket", "Event not found.", true, "Events", ACT_CANCEL_SELECT);
        return;
    }
    drawPageHeader("Cancel a Ticket", "Confirm cancellation", true, "Back", ACT_CANCEL_SELECT);
    double refund = seatPrice(event, pendingCancelSeat);
    int x = 150, y = 200, w = winW - 300, h = 230;
    drawCard(x, y, w, h);
    drawText(x + 32, y + 54, "Cancel seat " + to_string(pendingCancelSeat) + " of " + event->name + "?",
             colNavy, fontTitle);
    int cy = drawWrappedText(x + 32, y + 94, w - 64,
                             "Refund: " + formatMoney(refund) +
                             " to your original payment method. If someone is waiting, the seat is offered to them automatically.",
                             colMuted, fontNormal);
    (void)cy;
    drawButton(x + 32, y + h - 66, 170, 42, "Yes, Cancel Seat", ACT_DO_CANCEL);
    drawButton(x + 218, y + h - 66, 140, 42, "Keep Seat", ACT_CANCEL_SELECT, "", false);
}

void renderUndoMenu() {
    drawPageHeader("Undo Last Cancel", "Undo stack (LIFO) - newest cancellation first.",
                   true, "My Bookings", ACT_BOOKINGS);
    vector<CancelRecord> history = undoStack.toVector();
    int x = 48, y = 176, w = winW - 96, h = 360;
    drawCard(x, y, w, h);
    drawText(x + 24, y + 36, "Undo history (" + to_string(history.size()) +
             " record(s), newest first):", colNavy, fontBold);
    if (history.empty()) {
        drawText(x + 24, y + 76, "Nothing to undo.", colMuted, fontNormal);
    } else {
        int ly = y + 74;
        for (size_t i = 0; i < history.size() && i < 5; i++) {
            const CancelRecord& record = history[i];
            Event* event = events.findEvent(record.eventId);
            string eventName = (event != nullptr) ? event->name : "deleted event";
            string marker = (i == 0) ? "TOP -> " : "         ";
            drawText(x + 24, ly, marker + eventName + ", seat " + to_string(record.seat) +
                     ", user '" + record.username + "', " + formatMoney(record.refund),
                     colNavy, fontNormal);
            ly += 30;
        }
    }
    drawButton(x, y + h + 18, 190, 42, "Undo Most Recent", ACT_DO_UNDO, "", true,
               history.empty());
    drawButton(x + 206, y + h + 18, 130, 42, "Back", ACT_BOOKINGS, "", false);
}

void renderMyTickets() {
    drawPageHeader("My Tickets", "Your seats and ticket codes.", true, "My Bookings", ACT_BOOKINGS);
    vector<string> headers = {"Event", "Date", "Seat", "Tier", "Price", "Ticket code"};
    vector<int> widths = {220, 110, 70, 100, 120, 150};
    vector<vector<string>> rows;
    vector<string> keys;
    double totalPaid = 0;
    int ticketCount = 0;
    for (Event* event : events.getAllEvents()) {
        vector<int> mySeats = event->seats.getSeatsOwnedBy(currentUser);
        for (int seat : mySeats) {
            double price = seatPrice(event, seat);
            rows.push_back({event->name, event->date, to_string(seat), tierName(event, seat),
                            formatMoney(price), ticketRef(event, seat, currentUser)});
            keys.push_back("");
            totalPaid += price;
            ticketCount++;
        }
    }
    drawTable(48, 180, 920, headers, widths, rows, keys, "", 10, "(no tickets yet)");
    if (ticketCount == 0) {
        drawText(48, 512, "You have no tickets yet.", colMuted, fontNormal);
    }
    drawText(48, 552, to_string(ticketCount) + " ticket(s), total paid " + formatMoney(totalPaid),
             colNavy, fontTitle);
}

void renderMyWaitlists() {
    drawPageHeader("My Waitlists", "Events you are waiting for.", true, "My Bookings", ACT_BOOKINGS);
    vector<Event*> waitingEvents;
    vector<int> positions;
    for (Event* event : events.getAllEvents()) {
        int position = event->waitlist.positionOf(currentUser);
        if (position > 0) {
            waitingEvents.push_back(event);
            positions.push_back(position);
        }
    }
    if (waitingEvents.empty()) {
        drawCard(48, 180, winW - 96, 150);
        drawText(78, 228, "You are not on any waitlist.", colMuted, fontNormal);
        drawButton(48, 360, 150, 40, "Back", ACT_BOOKINGS, "", false);
        return;
    }
    drawText(48, 170, "Select a waitlist, then press Leave Selected Waitlist.",
             colMuted, fontNormal);
    vector<string> headers = {"Event", "Position", "Status"};
    vector<int> widths = {300, 110, 360};
    vector<vector<string>> rows;
    vector<string> keys;
    for (size_t i = 0; i < waitingEvents.size(); i++) {
        rows.push_back({waitingEvents[i]->name, to_string(positions[i]),
                        "Waiting on the regular waitlist"});
        keys.push_back(to_string(waitingEvents[i]->id));
    }
    drawTable(48, 184, 790, headers, widths, rows, keys, selectedRowId, 8);
    drawButton(48, 444, 230, 40, "Leave Selected Waitlist", ACT_LEAVE_WAITLIST, "", false);
    drawButton(294, 444, 130, 40, "Back", ACT_BOOKINGS, "", false);
}

// =============== Admin screens ===============
void renderAdminMenu() {
    if (!isAdmin()) {
        drawPageHeader("Admin Panel", "Admin only.", true, "Main Menu", ACT_MAIN);
        drawText(48, 190, "Admin only. Log in as 'admin' to use this option.", colDanger, fontBold);
        return;
    }
    drawPageHeader("Admin Panel", "Manage events and view sales reports.", true, "Main Menu", ACT_MAIN);
    struct Item { string label; string desc; Action action; };
    vector<Item> items = {
        {"[1] Add event", "Create a new event", ACT_ADD_EVENT},
        {"[2] Cancel event", "Cancel it and refund everyone", ACT_CANCEL_EVENT_SELECT},
        {"[3] Sales/order report", "View orders and totals", ACT_REPORT}
    };
    int gap = 16;
    int cardW = (winW - 72 - 2 * gap) / 3;
    for (size_t i = 0; i < items.size(); i++) {
        int x = 36 + (int)i * (cardW + gap);
        drawBigCard(x, 170, cardW, 88, items[i].label, items[i].desc, items[i].action);
    }
    drawButton(36, 290, 150, 40, "Back", ACT_MAIN, "", false);
}

void renderAddEvent() {
    int top = drawPageHeader("Add Event", "Create a new event with seat validation.",
                             true, "Admin Panel", ACT_ADMIN);
    int x = 36, y = top + 6, w = winW - 72, h = 330;
    drawCard(x, y, w, h);
    int leftX = x + 28, rightX = x + w / 2 + 12;
    int colW = w / 2 - 56;
    drawField(leftX, y + 26, colW, "Event name", &addName, 60);
    drawField(leftX, y + 94, colW, "Venue", &addVenue, 60);
    drawField(leftX, y + 162, colW, "Category (e.g. Concert, Conference, Sports)", &addCategory, 40);
    drawField(rightX, y + 26, colW, "Date (YYYY-MM-DD)", &addDate, 10);
    drawField(rightX, y + 94, colW, "Ticket price in ETB (1-100000)", &addPrice, 8);
    drawField(rightX, y + 162, colW, "Number of seats (1-200)", &addSeats, 5);
    drawButton(leftX, y + 250, 170, 42, "Create Event", ACT_SAVE_EVENT);
}

void renderCancelEventSelect() {
    drawPageHeader("Cancel Event", "Cancel an event and refund every booked seat.",
                   true, "Admin Panel", ACT_ADMIN);
    drawText(48, 170, "Select an event, then press Select Event.", colMuted, fontNormal);
    drawEventTable(events.getAllEvents(), 184, 11, true);
    drawButton(48, 524, 150, 38, "Select Event", ACT_SELECT_EVENT_CANCEL_EVENT);
}

void renderConfirmCancelEvent() {
    Event* event = events.findEvent(pendingCancelEventId);
    if (event == nullptr) {
        drawPageHeader("Cancel Event", "Event not found.", true, "Admin Panel", ACT_ADMIN);
        return;
    }
    drawPageHeader("Cancel Event", event->name, true, "Events", ACT_CANCEL_EVENT_SELECT);
    int bookedCount = event->seats.countBooked();
    int waitingCount = (int)event->waitlist.size();
    int x = 140, y = 200, w = winW - 280, h = 240;
    drawCard(x, y, w, h);
    drawText(x + 32, y + 52, event->name, colNavy, fontTitle);
    string summary = to_string(bookedCount) + " booked seat(s), " +
                     to_string(waitingCount) + " person(s) waiting.";
    drawText(x + 32, y + 94, summary, colNavy, fontNormal);
    int cy = drawWrappedText(x + 32, y + 126, w - 64,
                             "Cancel this event and refund everyone?", colMuted, fontNormal);
    (void)cy;
    drawButton(x + 32, y + h - 66, 190, 42, "Yes, Cancel Event", ACT_DO_CANCEL_EVENT);
    drawButton(x + 238, y + h - 66, 140, 42, "No, Go Back", ACT_CANCEL_EVENT_SELECT, "", false);
}

void renderReport() {
    int top = drawPageHeader("Sales / Order Report", "Filter orders and view totals.",
                             true, "Admin Panel", ACT_ADMIN);
    drawInlineField(48, top - 16, 150, "Event ID (0 = all)", &reportEventIdText, 8);
    drawInlineField(218, top - 16, 240, "Username (blank = all)", &reportUserText, 30);
    drawInlineField(478, top - 16, 300, "Action PURCHASE/CANCEL/WAITLIST_ASSIGN (blank = all)",
                    &reportActionText, 20);
    drawField(48, top + 52, 200, "From date (blank = any)", &reportFromText, 10);
    drawField(270, top + 52, 200, "To date (blank = any)", &reportToText, 10);
    drawButton(494, top + 78, 160, 36, "Apply Filters", ACT_APPLY_REPORT);

    int eventFilter = parseWhole(reportEventIdText, 0, 1000000);
    if (eventFilter < 0) eventFilter = -1;
    string userFilter = trimText(reportUserText);
    string actionFilter = trimText(reportActionText);
    for (char& ch : actionFilter) ch = (char)toupper((unsigned char)ch);
    if (actionFilter == "REFUND") actionFilter = "CANCEL";
    if (actionFilter == "ASSIGN") actionFilter = "WAITLIST_ASSIGN";
    string fromDate = trimText(reportFromText);
    string toDate = trimText(reportToText);

    vector<const OrderRecord*> selected;
    for (const OrderRecord& record : orders) {
        if (eventFilter > 0 && record.eventId != eventFilter) continue;
        if (!userFilter.empty()) {
            string lowerUser = record.user;
            string lowerFilter = userFilter;
            for (char& ch : lowerUser) ch = (char)tolower((unsigned char)ch);
            for (char& ch : lowerFilter) ch = (char)tolower((unsigned char)ch);
            if (lowerUser.find(lowerFilter) == string::npos) continue;
        }
        if (!actionFilter.empty()) {
            string upperAction = record.action;
            for (char& ch : upperAction) ch = (char)toupper((unsigned char)ch);
            if (upperAction != actionFilter) continue;
        }
        string day = record.time.substr(0, 10);
        if (!fromDate.empty() && day < fromDate) continue;
        if (!toDate.empty() && day > toDate) continue;
        selected.push_back(&record);
    }

    int tableY = top + 138;
    if (eventFilter == -1) {
        drawText(48, tableY + 24, "Please enter a whole number from 0 to 1000000.",
                 colDanger, fontBold);
        return;
    }
    if (selected.empty()) {
        drawText(48, tableY + 24, "No orders matched those filters.", colNavy, fontBold);
        return;
    }
    vector<string> headers = {"Time", "Booking ID", "User", "Action", "Event", "Seat", "Amount", "Ticket"};
    vector<int> widths = {112, 150, 70, 112, 170, 95, 105, 106};
    vector<vector<string>> rows;
    vector<string> keys;
    double sales = 0, refunds = 0, net = 0;
    for (const OrderRecord* record : selected) {
        rows.push_back({record->time, record->bookingId, record->user, record->action,
                        record->eventName, to_string(record->seat) + "(" + record->tier + ")",
                        formatMoney(record->amount), record->ticketCode});
        keys.push_back("");
        net += record->amount;
        if (record->amount >= 0) sales += record->amount;
        else refunds += -record->amount;
    }
    drawTable(48, tableY, 920, headers, widths, rows, keys, "", 9,
              "(no orders matched those filters)", fontSmall, fontSmallBold);
    drawText(48, tableY + 30 + 9 * 28 + 32,
             to_string(selected.size()) + " order(s), sales " + formatMoney(sales) +
             ", refunds " + formatMoney(refunds) + ", net " + formatMoney(net),
             colNavy, fontBold);
}

// =============== Render dispatch ===============
void renderScreen() {
    switch (screen) {
        case SCR_LOGIN_HOME: renderLoginHome(); break;
        case SCR_LOGIN_FORM: renderLoginForm(); break;
        case SCR_REGISTER_FORM: renderRegisterForm(); break;
        case SCR_MAIN: renderMainMenu(); break;
        case SCR_LIST_EVENTS: renderListEvents(); break;
        case SCR_SEARCH: renderSearch(); break;
        case SCR_SORT: renderSort(); break;
        case SCR_BOOKINGS: renderBookingsMenu(); break;
        case SCR_BOOK_SELECT: renderBookSelect(); break;
        case SCR_BOOK_FORM: renderBookForm(); break;
        case SCR_WAITLIST_OFFER: renderWaitlistOffer(); break;
        case SCR_CHECKOUT: renderCheckout(); break;
        case SCR_ETICKET: renderETicket(); break;
        case SCR_CANCEL_SELECT: renderCancelSelect(); break;
        case SCR_CANCEL_FORM: renderCancelForm(); break;
        case SCR_CONFIRM_CANCEL: renderConfirmCancel(); break;
        case SCR_UNDO_MENU: renderUndoMenu(); break;
        case SCR_MY_TICKETS: renderMyTickets(); break;
        case SCR_WAITLISTS: renderMyWaitlists(); break;
        case SCR_ADMIN: renderAdminMenu(); break;
        case SCR_ADD_EVENT: renderAddEvent(); break;
        case SCR_CANCEL_EVENT_SELECT: renderCancelEventSelect(); break;
        case SCR_CONFIRM_CANCEL_EVENT: renderConfirmCancelEvent(); break;
        case SCR_REPORT: renderReport(); break;
    }
}

// =============== Booking helper ===============
void beginBooking(int eventId) {
    Event* event = events.findEvent(eventId);
    if (event == nullptr) return;
    if (event->isCancelled) {
        showMessage("Event cancelled", "That event has been cancelled.");
        return;
    }
    if (event->seats.isSoldOut()) {
        waitlistEventId = eventId;
        gotoScreen(SCR_WAITLIST_OFFER);
        return;
    }
    bookingEventId = eventId;
    bookingSeatText = "0";
    gotoScreen(SCR_BOOK_FORM);
}

// =============== Action handling ===============
void handleAction(Action action, const string& data) {
    switch (action) {
        case ACT_SHOW_LOGIN_FORM:
            loginUserText = "";
            loginPassText = "";
            gotoScreen(SCR_LOGIN_FORM);
            break;
        case ACT_SHOW_REGISTER_FORM:
            regUserText = "";
            regPassText = "";
            gotoScreen(SCR_REGISTER_FORM);
            break;
        case ACT_LOGIN_HOME:
            gotoScreen(SCR_LOGIN_HOME);
            break;
        case ACT_DO_LOGIN: {
            string username = trimText(loginUserText);
            string password = trimText(loginPassText);
            if (username.empty() || password.empty()) {
                showMessage("Login", "Username and password cannot be empty.");
                break;
            }
            if (users.count(username) == 0 ||
                users[username].passwordHash != hashPassword(username, password)) {
                loginPassText = "";
                showMessage("Login", "Wrong username or password.");
                break;
            }
            currentUser = username;
            gotoScreen(SCR_MAIN);
            break;
        }
        case ACT_DO_REGISTER: {
            string username = trimText(regUserText);
            string password = trimText(regPassText);
            if (username.empty() || password.empty()) {
                showMessage("Register", "Input cannot be empty. Try again.");
                break;
            }
            if (username.find('|') != string::npos || password.find('|') != string::npos) {
                showMessage("Register", "The '|' character is not allowed.");
                break;
            }
            if (users.count(username) > 0) {
                showMessage("Register", "That username is already taken.");
                break;
            }
            users[username] = {hashPassword(username, password)};
            currentUser = username;
            regUserText = "";
            regPassText = "";
            showMessage("Register", "Account created. You are now logged in as '" +
                        username + "'.", [] { gotoScreen(SCR_MAIN); });
            break;
        }
        case ACT_MAIN:
            if (isLoggedIn()) gotoScreen(SCR_MAIN);
            else gotoScreen(SCR_LOGIN_HOME);
            break;
        case ACT_LOGOUT: {
            if (!isLoggedIn()) { gotoScreen(SCR_LOGIN_HOME); break; }
            string who = currentUser;
            currentUser = "";
            showMessage("Logout", "Goodbye, " + who + ". You are now logged out.",
                        [] { gotoScreen(SCR_LOGIN_HOME); });
            break;
        }
        case ACT_EXIT:
            running = false;
            break;
        case ACT_LIST_EVENTS: gotoScreen(SCR_LIST_EVENTS); break;
        case ACT_SEARCH: gotoScreen(SCR_SEARCH); break;
        case ACT_DO_SEARCH: render(); break;
        case ACT_CLEAR_SEARCH:
            searchQuery = "";
            render();
            break;
        case ACT_SORT: gotoScreen(SCR_SORT); break;
        case ACT_BOOKINGS:
            if (isLoggedIn()) gotoScreen(SCR_BOOKINGS);
            break;
        case ACT_BOOK_SELECT: gotoScreen(SCR_BOOK_SELECT); break;
        case ACT_SELECT_EVENT_BOOK:
            if (selectedRowId.empty()) {
                showMessage("Select an event", "Please select an event first.");
            } else {
                beginBooking(stoi(selectedRowId));
            }
            break;
        case ACT_BOOK_CONTINUE: {
            Event* event = currentBookingEvent();
            if (event == nullptr) { gotoScreen(SCR_BOOK_SELECT); break; }
            int seat = parseWhole(bookingSeatText, 0, event->totalSeats);
            if (seat < 0) {
                showMessage("Seat number", "Please enter a whole number from 0 to " +
                            to_string(event->totalSeats) + ".");
                break;
            }
            if (seat == 0) seat = event->seats.findFirstAvailable();
            if (!event->seats.bookSeat(seat, currentUser)) {
                showMessage("Seat unavailable", "Seat " + to_string(seat) + " is already taken.");
                break;
            }
            checkoutEventId = bookingEventId;
            checkoutSeat = seat;
            payMethod = 1;
            gotoScreen(SCR_CHECKOUT);
            break;
        }
        case ACT_JOIN_WAITLIST: {
            Event* event = events.findEvent(waitlistEventId);
            if (event == nullptr) { gotoScreen(SCR_BOOKINGS); break; }
            if (event->waitlist.contains(currentUser)) {
                showMessage("Waitlist", "You are already on the waitlist.");
                break;
            }
            event->waitlist.enqueue(currentUser);
            int position = event->waitlist.positionOf(currentUser);
            showMessage("Waitlist", "Added to the waitlist at position " +
                        to_string(position) + ".", [] { gotoScreen(SCR_BOOKINGS); });
            break;
        }
        case ACT_NO_WAITLIST: gotoScreen(SCR_BOOK_SELECT); break;
        case ACT_CHOOSE_PAY:
            payMethod = atoi(data.c_str());
            render();
            break;
        case ACT_CANCEL_PAYMENT: {
            Event* event = events.findEvent(checkoutEventId);
            if (event != nullptr) event->seats.releaseSeat(checkoutSeat);
            showMessage("Payment cancelled", "Payment cancelled. Your seats were released.",
                        [] { gotoScreen(SCR_BOOKINGS); });
            break;
        }
        case ACT_PAY: {
            Event* event = events.findEvent(checkoutEventId);
            if (event == nullptr) { gotoScreen(SCR_BOOKINGS); break; }
            double amount = seatPrice(event, checkoutSeat);
            addOrder("PURCHASE", event, checkoutSeat, currentUser, amount);
            const char* names[3] = {"Telebirr", "CBE Birr", "Bank card"};
            int method = max(1, min(3, payMethod));
            eticketEventId = checkoutEventId;
            eticketSeat = checkoutSeat;
            showMessage("Payment received", "Payment of " + formatMoney(amount) +
                        " received via " + names[method - 1] + " (simulated).",
                        [] { gotoScreen(SCR_ETICKET); });
            break;
        }
        case ACT_ETICKET_OK: gotoScreen(SCR_BOOKINGS); break;
        case ACT_CANCEL_SELECT: gotoScreen(SCR_CANCEL_SELECT); break;
        case ACT_SELECT_EVENT_CANCEL: {
            if (selectedRowId.empty()) {
                showMessage("Cancel ticket", "Please select an event first.");
                break;
            }
            Event* event = events.findEvent(stoi(selectedRowId));
            if (event == nullptr) break;
            vector<int> mySeats = event->seats.getSeatsOwnedBy(currentUser);
            if (mySeats.empty()) {
                showMessage("Cancel ticket", "You have no seats for this event.");
                break;
            }
            cancelEventId = event->id;
            cancelSeat = mySeats[0];
            gotoScreen(SCR_CANCEL_FORM);
            break;
        }
        case ACT_CANCEL_CONFIRM: {
            Event* event = events.findEvent(cancelEventId);
            if (event == nullptr) break;
            pendingCancelEventId = cancelEventId;
            pendingCancelSeat = cancelSeat;
            gotoScreen(SCR_CONFIRM_CANCEL);
            break;
        }
        case ACT_DO_CANCEL: {
            Event* event = events.findEvent(pendingCancelEventId);
            if (event == nullptr) { gotoScreen(SCR_BOOKINGS); break; }
            if (event->seats.getOwner(pendingCancelSeat) != currentUser) {
                showMessage("Cancel ticket", "Seat " + to_string(pendingCancelSeat) + " is not yours.");
                break;
            }
            double refund = seatPrice(event, pendingCancelSeat);
            event->seats.releaseSeat(pendingCancelSeat);
            addOrder("CANCEL", event, pendingCancelSeat, currentUser, -refund);
            undoStack.push(CancelRecord{event->id, pendingCancelSeat, currentUser, refund});
            string promoted = promoteNextWaiting(event, pendingCancelSeat);
            string text = "Cancelled seat " + to_string(pendingCancelSeat) + ". Refund: " +
                          formatMoney(refund) + " to your original payment method.";
            if (!promoted.empty()) text += "\n\n" + promoted;
            showMessage("Refund", text, [] { gotoScreen(SCR_BOOKINGS); });
            break;
        }
        case ACT_UNDO_MENU: gotoScreen(SCR_UNDO_MENU); break;
        case ACT_DO_UNDO: {
            if (undoStack.empty()) {
                showMessage("Undo", "Nothing to undo.");
                break;
            }
            CancelRecord last = undoStack.top();
            if (last.username != currentUser && !isAdmin()) {
                showMessage("Undo", "The most recent cancellation belongs to another user (stack = LIFO).");
                break;
            }
            undoStack.pop();
            Event* event = events.findEvent(last.eventId);
            if (event == nullptr || event->isCancelled) {
                showMessage("Undo", "Cannot undo: that event no longer exists.");
                break;
            }
            if (!event->seats.bookSeat(last.seat, last.username)) {
                showMessage("Undo", "Cannot undo: seat " + to_string(last.seat) +
                            " was already given to someone from the waitlist.");
                break;
            }
            double amount = seatPrice(event, last.seat);
            addOrder("PURCHASE", event, last.seat, last.username, amount);
            showMessage("Undo", "Undo successful: seat " + to_string(last.seat) + " of " +
                        event->name + " is back with '" + last.username + "'.");
            break;
        }
        case ACT_MY_TICKETS: gotoScreen(SCR_MY_TICKETS); break;
        case ACT_WAITLISTS: gotoScreen(SCR_WAITLISTS); break;
        case ACT_LEAVE_WAITLIST: {
            if (selectedRowId.empty()) {
                showMessage("Waitlist", "Please select a waitlist first.");
                break;
            }
            Event* event = events.findEvent(stoi(selectedRowId));
            if (event == nullptr) break;
            event->waitlist.removeUser(currentUser);
            selectedRowId = "";
            showMessage("Waitlist", "You left the waitlist for " + event->name + ".");
            break;
        }
        case ACT_ADMIN:
            if (!isAdmin()) {
                showMessage("Admin only", "Admin only. Log in as 'admin' to use this option.",
                            [] { gotoScreen(SCR_MAIN); });
            } else {
                gotoScreen(SCR_ADMIN);
            }
            break;
        case ACT_ADD_EVENT:
            if (!isAdmin()) {
                showMessage("Admin only", "Admin only. Log in as 'admin' to use this option.",
                            [] { gotoScreen(SCR_MAIN); });
            } else {
                gotoScreen(SCR_ADD_EVENT);
            }
            break;
        case ACT_SAVE_EVENT: {
            string name = trimText(addName);
            string venue = trimText(addVenue);
            string category = trimText(addCategory);
            if (name.empty() || venue.empty() || category.empty()) {
                showMessage("Invalid input", "Input cannot be empty. Try again.");
                break;
            }
            if (name.find('|') != string::npos || venue.find('|') != string::npos ||
                category.find('|') != string::npos) {
                showMessage("Invalid input", "The '|' character is not allowed.");
                break;
            }
            string date = trimText(addDate);
            if (!isValidDate(date)) {
                showMessage("Invalid date", "Use the format YYYY-MM-DD with a real date, e.g. 2026-02-15.");
                break;
            }
            int price = parseWhole(addPrice, 1, 100000);
            if (price < 0) {
                showMessage("Invalid price", "Please enter a whole number from 1 to 100000.");
                break;
            }
            int seatCount = parseWhole(addSeats, 1, MAX_SEATS);
            if (seatCount < 0) {
                showMessage("Invalid seats", "Please enter a whole number from 1 to 200.");
                break;
            }
            int newId = events.getMaxId() + 1;
            events.addEvent(newId, name, venue, category, date, price, seatCount);
            showMessage("Event created", "Event '" + name + "' created with ID " +
                        to_string(newId) + ".", [] { gotoScreen(SCR_ADMIN); });
            break;
        }
        case ACT_CANCEL_EVENT_SELECT:
            if (!isAdmin()) {
                showMessage("Admin only", "Admin only. Log in as 'admin' to use this option.",
                            [] { gotoScreen(SCR_MAIN); });
            } else {
                gotoScreen(SCR_CANCEL_EVENT_SELECT);
            }
            break;
        case ACT_SELECT_EVENT_CANCEL_EVENT: {
            if (selectedRowId.empty()) {
                showMessage("Cancel event", "Please select an event first.");
                break;
            }
            Event* event = events.findEvent(stoi(selectedRowId));
            if (event == nullptr) break;
            if (event->isCancelled) {
                showMessage("Cancel event", "That event has been cancelled.");
                break;
            }
            pendingCancelEventId = event->id;
            gotoScreen(SCR_CONFIRM_CANCEL_EVENT);
            break;
        }
        case ACT_DO_CANCEL_EVENT: {
            Event* event = events.findEvent(pendingCancelEventId);
            if (event == nullptr || event->isCancelled) { gotoScreen(SCR_ADMIN); break; }
            int bookedCount = event->seats.countBooked();
            int waitingCount = (int)event->waitlist.size();
            double refundTotal = 0;
            vector<pair<int, string>> bookedSeats = event->seats.getBookedSeats();
            for (const pair<int, string>& seatAndOwner : bookedSeats) {
                double refund = seatPrice(event, seatAndOwner.first);
                addOrder("CANCEL", event, seatAndOwner.first, seatAndOwner.second, -refund);
                refundTotal += refund;
            }
            event->seats.releaseAll();
            event->waitlist.clear();
            int undoRemoved = undoStack.removeEventRecords(event->id);
            event->isCancelled = true;
            showMessage("Event cancelled",
                        "Event cancelled. Refunded " + to_string(bookedCount) + " seat(s) = " +
                        formatMoney(refundTotal) + ", cleared " + to_string(waitingCount) +
                        " waiting, removed " + to_string(undoRemoved) + " undo record(s).",
                        [] { gotoScreen(SCR_ADMIN); });
            break;
        }
        case ACT_REPORT:
            if (!isAdmin()) {
                showMessage("Admin only", "Admin only. Log in as 'admin' to use this option.",
                            [] { gotoScreen(SCR_MAIN); });
            } else {
                gotoScreen(SCR_REPORT);
            }
            break;
        case ACT_APPLY_REPORT:
            if (parseWhole(reportEventIdText, 0, 1000000) < 0) {
                showMessage("Report", "Please enter a whole number from 0 to 1000000.");
            } else {
                render();
            }
            break;
        case ACT_ROW:
            if (screen == SCR_CANCEL_FORM) {
                cancelSeat = atoi(data.c_str());
                selectedRowId = data;
            } else {
                selectedRowId = data;
            }
            render();
            break;
        default:
            break;
    }
}

void triggerDefaultAction() {
    switch (screen) {
        case SCR_LOGIN_FORM: handleAction(ACT_DO_LOGIN, ""); break;
        case SCR_REGISTER_FORM: handleAction(ACT_DO_REGISTER, ""); break;
        case SCR_SEARCH: handleAction(ACT_DO_SEARCH, ""); break;
        case SCR_BOOK_FORM: handleAction(ACT_BOOK_CONTINUE, ""); break;
        case SCR_ADD_EVENT: handleAction(ACT_SAVE_EVENT, ""); break;
        case SCR_REPORT: handleAction(ACT_APPLY_REPORT, ""); break;
        default: break;
    }
}

// =============== Input events ===============
void handleClick(int mx, int my) {
    if (hasMessage) {
        if (mx >= modalOkRect.x && mx < modalOkRect.x + modalOkRect.w &&
            my >= modalOkRect.y && my < modalOkRect.y + modalOkRect.h) {
            dismissMessage();
        }
        return;
    }
    for (int i = (int)clickHits.size() - 1; i >= 0; i--) {
        const ClickHit& hit = clickHits[i];
        if (mx >= hit.x && mx < hit.x + hit.w && my >= hit.y && my < hit.y + hit.h) {
            handleAction(hit.action, hit.data);
            return;
        }
    }
    for (int i = (int)fieldHits.size() - 1; i >= 0; i--) {
        const FieldHit& field = fieldHits[i];
        if (mx >= field.x && mx < field.x + field.w &&
            my >= field.y && my < field.y + field.h) {
            focusedField = field.value;
            render();
            return;
        }
    }
    if (focusedField != nullptr) {
        focusedField = nullptr;
        render();
    }
}

void handleKey(XKeyEvent& event) {
    char buffer[32];
    KeySym key = 0;
    int length = XLookupString(&event, buffer, sizeof(buffer), &key, nullptr);
    if (hasMessage) {
        if (key == XK_Return || key == XK_KP_Enter || key == XK_Escape || key == XK_space) {
            dismissMessage();
        }
        return;
    }
    if (key == XK_Tab) {
        if (!fieldHits.empty()) {
            int next = 0;
            for (size_t i = 0; i < fieldHits.size(); i++) {
                if (fieldHits[i].value == focusedField) {
                    next = ((int)i + 1) % (int)fieldHits.size();
                    break;
                }
            }
            focusedField = fieldHits[next].value;
            render();
        }
        return;
    }
    if (focusedField != nullptr) {
        if (key == XK_BackSpace) {
            if (!focusedField->empty()) focusedField->pop_back();
            render();
            return;
        }
        if (key == XK_Return || key == XK_KP_Enter) {
            triggerDefaultAction();
            return;
        }
        int maxLength = 60;
        for (const FieldHit& field : fieldHits) {
            if (field.value == focusedField) { maxLength = field.maxLen; break; }
        }
        bool changed = false;
        for (int i = 0; i < length; i++) {
            unsigned char ch = (unsigned char)buffer[i];
            if (ch >= 32 && ch < 127 && (int)focusedField->size() < maxLength) {
                *focusedField += (char)ch;
                changed = true;
            }
        }
        if (changed) render();
        return;
    }
    if (key == XK_Return || key == XK_KP_Enter) {
        triggerDefaultAction();
    }
}

// =============== Main ===============
int main() {
    dpy = XOpenDisplay(nullptr);
    if (dpy == nullptr) {
        fprintf(stderr, "Cannot open X display. Run EventPro on a desktop session.\n");
        return 1;
    }
    xscreen = DefaultScreen(dpy);
    win = XCreateSimpleWindow(dpy, RootWindow(dpy, xscreen), 0, 0, winW, winH, 0,
                              BlackPixel(dpy, xscreen), WhitePixel(dpy, xscreen));
    XStoreName(dpy, win, "EventPro - Event Ticketing & Seat Reservation System");
    XSelectInput(dpy, win, ExposureMask | ButtonPressMask | PointerMotionMask |
                          KeyPressMask | StructureNotifyMask);
    wmDelete = XInternAtom(dpy, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(dpy, win, &wmDelete, 1);
    XSizeHints hints;
    hints.flags = PMinSize;
    hints.min_width = 1000;
    hints.min_height = 700;
    XSetWMNormalHints(dpy, win, &hints);
    gc = XCreateGC(dpy, win, 0, nullptr);
    fontNormal = loadFont("9x15", "fixed");
    fontBold = loadFont("9x15bold", "9x15");
    fontTitle = loadFont("10x20", "9x15bold");
    fontSmall = loadFont("6x13", "fixed");
    fontSmallBold = loadFont("6x13bold", "9x15bold");
    initColors();
    XMapWindow(dpy, win);
    XFlush(dpy);
    createBuffer();
    resetData();
    gotoScreen(SCR_LOGIN_HOME);

    while (running) {
        XEvent event;
        XNextEvent(dpy, &event);
        switch (event.type) {
            case Expose:
                if (event.xexpose.count == 0) render();
                break;
            case ConfigureNotify:
                if (event.xconfigure.width != winW || event.xconfigure.height != winH) {
                    winW = event.xconfigure.width;
                    winH = event.xconfigure.height;
                    createBuffer();
                    render();
                }
                break;
            case MotionNotify:
                if (event.xmotion.x != mouseX || event.xmotion.y != mouseY) {
                    mouseX = event.xmotion.x;
                    mouseY = event.xmotion.y;
                    render();
                }
                break;
            case ButtonPress:
                mouseX = event.xbutton.x;
                mouseY = event.xbutton.y;
                if (event.xbutton.button == Button4) {
                    scrollOffset -= 2;
                    render();
                } else if (event.xbutton.button == Button5) {
                    scrollOffset += 2;
                    render();
                } else if (event.xbutton.button == Button1) {
                    handleClick(mouseX, mouseY);
                }
                break;
            case KeyPress:
                handleKey(event.xkey);
                break;
            case ClientMessage:
                if ((Atom)event.xclient.data.l[0] == wmDelete) running = false;
                break;
            default:
                break;
        }
    }
    XFreePixmap(dpy, buffer);
    XFreeGC(dpy, gc);
    XDestroyWindow(dpy, win);
    XCloseDisplay(dpy);
    return 0;
}
