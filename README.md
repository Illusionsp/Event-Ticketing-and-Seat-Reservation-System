# Event Ticketing & Seat Reservation System (EventPro)

A console ticketing app.Users browse events, pick seats, pay, get an e-ticket, join
waitlists and undo cancellations. Underneath, every feature is built on a data structure.
- Standard library only, no third-party code
- Memory-checked: no crashes and no leaks in the full test run
- Never crashes on bad input (letters, negatives, empty lines, `12abc`)

---

## 1. Quick start

You need a C++17 compiler (g++ 7 or newer; tested with g++).

| System | Command |
|--------|---------|
| Linux / macOS | `./build.sh` or `make run` |
| Windows (MinGW g++) | double-click `build.bat` |
| Any system | `g++ -std=c++17 -Wall -Wextra -o EventPro src/main.cpp` then run `./EventPro` (`EventPro.exe` on Windows) |
| Automated check (Linux/macOS) | `./tests/run_smoke_test.sh` — builds in a temp folder and runs 12 flow checks |

**Demo accounts**

| Username | Password | What it can do |
|----------|----------|----------------|
| `admin` | `admin123` | Everything, including the Admin panel |
| `vip1` | `vip123` | VIP: joins the priority queue when an event is sold out |
| `user1` | `pass123` | Regular user |

**Sample events:** Rock Concert (Millennium Hall, 2026-02-15, 500 ETB, 10 seats) and
Tech Summit (Skylight Hotel, 2026-03-10, 1200 ETB, 10 seats).

> Colors use ANSI codes. They work in Windows Terminal, PowerShell, VS Code and Linux/macOS terminals.
> In the very old `cmd.exe` you may see strange characters like `[32m`; everything still works.

---

## 2. What the menu looks like

The menu is **nested**: 6 groups on the main page, each opening a short submenu with `0` to go back.
Locked options show what you need (`[login]`, `[admin]`).

```
  +----------------------------------------------------------------+
  |           EVENT TICKETING & SEAT RESERVATION SYSTEM            |
  |             EventPro  -  SWEG 3103 Data Structures             |
  +----------------------------------------------------------------+
  | User:  guest (not logged in)                         Events: 2 |
  | Menu:  Main                                                    |
  +----------------------------------------------------------------+
  | [1] Account             Login, register, change password       |
  | [2] Browse events       Search, sort, see the seats            |
  | [3] My bookings         Book, tickets, orders, alerts  [login] |
  | [4] Venue navigation    Find your way inside the venue         |
  | [5] Admin panel         Events, edit, check-in, sales  [admin] |
  | [6] Tools               Benchmark, hash view, save/load        |
  +----------------------------------------------------------------+
  | [0] Exit                                                       |
  | Demo accounts: admin/admin123  vip1/vip123  user1/pass123      |
  +----------------------------------------------------------------+
```

```
Main
 1. Account           -> Login | Register | Change password | Logout
 2. Browse events     -> List all | Search/filter | By category | By date range | Sort events | Seat grid | Seat tree
 3. My bookings       -> Book a seat | Book multiple | Cancel | Undo | My tickets | Order history | Export tickets | Notifications | My waitlists
 4. Venue navigation  (runs directly)
 5. Admin panel       -> Add event | Cancel event | Ticket check-in | Sales/order report | Revenue report | Top-selling | Edit event
 6. Tools             -> Sorting benchmark | Hash table viewer | Save data | Load data | Reset sample data
 0. Exit
```

---

## 3. Features

### Like a real ticketing app
| Feature | What it does |
|---------|--------------|
| Accounts | Register, log in/out and change password. Passwords are stored as a salted hash, never as plain text |
| Seat price tiers | The first 20% of seats are **Front** seats at 1.5 x the base price (Rock Concert: seats 1-2 = 750 ETB, others 500 ETB) |
| Seat hold and payment | A chosen seat is held while you pay with Telebirr, CBE Birr or Bank card (**simulated**, no real money). Cancel or take over 120 seconds and the seat is released |
| E-ticket | Every paid seat gets a ticket with a code such as `EP-1-1-BFE5` |
| Ticket check-in | Admin verifies a ticket code, sees the event/seat/holder, and marks it `USED`; duplicate check-ins are blocked |
| Book several seats | All-or-nothing: if one seat is taken, none are booked |
| Cancel with refund | Refund uses the seat's real price; the next person in line gets the seat automatically (VIPs first) |
| Undo last cancel | Restores your most recent cancellation if the seat is still free |
| Waitlists | Sold-out events have a first-come-first-served waitlist and a VIP priority queue; you can see your place and leave |
| My tickets | Your seats in every event, tier, ticket codes, `USED` status and the total you paid |
| Export tickets | Save your current e-tickets to `eventpro_tickets_<username>.txt` |
| Order history | Purchases, refunds and waitlist assignments with booking IDs, ticket codes, timestamps and net paid |
| Notifications | Unread alerts are shown on login; full inbox under My bookings |
| Auto-save | Every change is saved automatically; the program resumes where you stopped |
| Admin tools | Add/cancel events, check in tickets, filter/export sales orders, revenue report, top-selling ranking |
| Admin edit event | Rename or reschedule an event; price and seat count can change only when no seats are booked and nobody is waiting |
| Venue navigation | Shows the route with the fewest stops (BFS) and the shortest route in metres (Dijkstra) |

### For learning (making the data structures visible)
| Feature | What it shows |
|---------|---------------|
| Seat tree | The seat BST drawn sideways with pre-, in- and post-order lists and its height |
| Hash table viewer | Every bucket and its linked-list chain; register a user named `abebe` to see a collision with `user1` |
| Sort events | Your own stable merge sort on real events (by price, date, name or tickets sold) |
| Enhanced search | Linear scan with keyword, category, date, price, availability filters and optional stable sort |
| Sorting benchmark | Bubble, insertion, merge, quick and heap sort timed on the same data, plus linear vs binary search |

---

## 4. Which data structure is used where

| Feature | Data structure | File | Course week | Complexity |
|---------|----------------|------|-------------|------------|
| Find an event by ID | Hash table + chaining | `EventHashTable.h` | 14, 5 | O(1) average |
| Seats of an event | Binary search tree | `SeatBST.h` | 8-9 | O(log n) |
| Sold-out waitlist | Queue (FIFO) | `WaitlistQueue.h` | 7 | O(1) |
| VIP priority booking | Priority queue (max-heap) | `VIPQueue.h` | 7, 12 | O(log n) |
| Undo last cancel | Stack (LIFO) | `UndoStack.h` | 6 | O(1) |
| User accounts | Hash table, string key (djb2) | `UserManager.h` | 14 | O(1) average |
| Ticket check-in lookup | Hash map (`std::unordered_map`) | `EventManager.h` | 14 | O(1) average |
| Orders and notifications | Dynamic arrays (`std::vector`) | `EventManager.h` | 2, 6 | O(1) append, O(n) scan |
| Admin edit event | Hash lookup + optional BST rebuild | `EventManager.h` | 8-9, 14 | O(1) find, O(n) rebuild |
| Venue navigation | Graph: BFS and Dijkstra | `VenueGraph.h` | 10-11 | O(V+E), O((V+E) log V) |
| Sorting and searching | 5 sorts, linear and binary search | `Sorting.h` | 3, 4, 12, 13 | O(n^2) to O(n log n) |
| Top-selling events | Max-heap (`std::priority_queue`) | `EventManager.h` | 12 | O(log n) per pop |
| Everything together | Controller + menus + file I/O | `EventManager.h` | 3-14 | - |


---

## 5. Folder structure

```
Event Ticketing and Seat Reservation System/
|-- README.md                  this file
|-- Makefile                   make / make run / make clean
|-- build.sh                   build and run on Linux / macOS
|-- build.bat                  build and run on Windows (MinGW)
|-- src/                       the 10 source files (kept flat on purpose)
|   |-- main.cpp                 entry point
|   |-- EventManager.h           controller: menus, input, rules, file I/O, owns the memory
|   |-- EventHashTable.h         hash table of events (also defines the Event record)
|   |-- SeatBST.h                binary search tree of seats
|   |-- WaitlistQueue.h          FIFO queue
|   |-- VIPQueue.h               priority queue (heap)
|   |-- UndoStack.h              stack
|   |-- UserManager.h            hash table of users
|   |-- VenueGraph.h             graph, BFS, Dijkstra
|   `-- Sorting.h                sorting and searching algorithms
|-- docs/
|   |-- ARCHITECTURE.md          module map, ownership rules, how the modules work together, file format
|   |-- TEST_SCRIPT.md           presentation script with expected results
|   `-- VIVA_CHEAT_SHEET.md      every feature: structure, complexity, edge case
`-- tests/
    `-- run_smoke_test.sh        12-check automated build + flow test (Linux/macOS)
```

Data files are created in the folder you run the program from: `eventpro_users.txt`,
`eventpro_events.txt`, `eventpro_orders.txt`, `eventpro_checkins.txt` and
`eventpro_notifications.txt`. Tickets/reports can also be exported to text files.

---

## 6. How to prepare for the presentation

1. Run **Tools > Reset sample data** (`6 > 5`) so you start from the sample data.
2. Follow `docs/TEST_SCRIPT.md` two or three times until you can do it without looking.
3. Learn `docs/VIVA_CHEAT_SHEET.md`: for each feature, the data structure, the complexity and one edge case.
4. Read `docs/ARCHITECTURE.md` so you can explain why each module exists and who owns the memory.
5. Be ready to walk through `SeatBST.h`, `EventHashTable.h`, `WaitlistQueue.h` and `UndoStack.h` line by line.

---

## 7. Limitations (be honest in the viva)

- **Payment is simulated.** No real money, card or phone data is used.
- **Password hashing is educational.** It is a simple djb2 hash with the username as salt. Real systems use bcrypt or Argon2.
- **One user at a time.** A real system needs a database and locking so thousands of people can book at once.
- **Seat holds are checked at payment time.** With one user there is no background timer.
- **Data is stored in text files**, where a real system would use a database (whose indexes are B-trees, relatives of the BST).

---

