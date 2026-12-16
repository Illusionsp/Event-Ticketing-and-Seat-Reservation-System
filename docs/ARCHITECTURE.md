# Architecture

EventPro is split into **modules**. Each data structure lives in its own header and knows nothing about
the screen. One controller (`EventManager.h`) connects them and talks to the user.

## Module map

```
                       main.cpp
                  creates EventManager, calls run()
                            |
                            v
 +-----------------------------------------------------------------+
 |  EventManager.h   CONTROLLER + USER INTERFACE                    |
 |  menus, input checking, business rules, file saving/loading      |
 |  OWNS every Event and deletes it in its destructor               |
 +--+-----------+-----------+-----------+-----------+--------------+
    |           |           |           |           |
    v           v           v           v           v
 EventHash   UserManager  UndoStack  VenueGraph   Sorting
 Table.h     .h           .h         .h           .h
 hash table  hash table   stack      graph        5 sorts +
 (int key)   (string key) (LIFO)     BFS/Dijkstra 2 searches
    |
    |  each Event points to its own:
    +--> SeatBST.h        binary search tree of seats
    +--> WaitlistQueue.h  FIFO queue (regular users)
    +--> VIPQueue.h       priority queue / max-heap (VIP users)
```

## Responsibilities

| File | Data structure | Course week | Responsibility |
|------|----------------|-------------|----------------|
| `main.cpp` | - | - | Starts the program |
| `EventManager.h` | Controller | 3-14 | Menus, input, rules, owns the memory, file I/O |
| `EventHashTable.h` | Hash table + linked-list chaining | 14, 5, 4 | Events by ID in O(1); also category and date-range search |
| `SeatBST.h` | Binary search tree (built balanced) | 8-9 | Seats of one event: search, book, release, traversals |
| `WaitlistQueue.h` | Queue (linked list) | 7 | Sold-out waitlist, first come first served |
| `VIPQueue.h` | Priority queue (binary max-heap) | 7, 12 | VIPs are served before the regular waitlist |
| `UndoStack.h` | Stack (linked list) | 6 | Undo the last cancellation |
| `UserManager.h` | Hash table with string keys (djb2) | 14 | Accounts, login, salted password hash |
| `VenueGraph.h` | Weighted graph (adjacency list) | 10-11 | BFS = fewest stops, Dijkstra = shortest distance |
| `Sorting.h` | Arrays | 3, 4, 12, 13 | Bubble, insertion, merge, quick, heap sort; linear and binary search |

## Design rules

1. **Data structure headers never print or read input.** That makes each one easy to explain and test alone.
2. **All memory is owned by `EventManager`.** It creates each `Event` with its `SeatBST`, `WaitlistQueue` and
   `VIPQueue`, and deletes all of them in its destructor. Every class also frees its own nodes.
3. **Copying is disabled** on every class that owns memory, so nothing can be freed twice.
4. **Every number the user types is read as a whole line and checked**, so letters, negatives, empty input and
   `12abc` can never crash the program.
5. **Only the C++17 standard library is used.** No templates, no third-party code.

## How the modules work together

**Book a seat** (`My bookings > Book a seat`)
1. Hash table finds the event by ID.
2. BST checks the seat and **holds** it for the user.
3. Checkout (simulated payment, 120-second hold). If the user cancels or is too slow, the BST seat is released.
4. On success: sales and revenue are updated, an e-ticket is printed, and the data is auto-saved.
5. If the event is sold out: a VIP joins the priority queue, a regular user joins the FIFO waitlist.

**Cancel a ticket** (`My bookings > Cancel a ticket`)
1. BST releases the seat. Revenue and the buyer's counters go down by the seat's real price.
2. The cancellation is pushed on the undo stack.
3. The VIP heap is checked first, then the FIFO queue. The first waiting person gets the seat automatically.

**Cancel an event** (`Admin panel > Cancel event`), the biggest example
BST (refund every booked seat) + FIFO queue (clear) + VIP heap (clear) + undo stack (remove that event's
records) + revenue (reset), all in one action.

**Edit an event** (`Admin panel > Edit event`)
1. The hash table finds the event by ID; blank fields keep their current values.
2. Name, venue, category and date can change at any time; booked and waiting users are notified.
3. Price and seat count are locked while seats are booked or people are waiting, because those values
   define ticket tiers and refund amounts.
4. When the event is empty, a new seat count rebuilds the balanced BST from scratch; the change is auto-saved.

## Save file format

The data files are plain text with fields separated by `|`, written next to the program after every change.

```
eventpro_users.txt           eventpro_events.txt
#v2                          EVENT|id|name|venue|category|date|price|totalSeats|cancelled
username|hash|isVIP|tickets  SEAT|seatNumber|username     (belongs to the EVENT above it)
                             WAIT|username                 (FIFO order)
                             VIP|username|priority         (service order)

eventpro_orders.txt          eventpro_checkins.txt        eventpro_notifications.txt
#v2                          #v1                          #v1
time|user|action|eventId|    ticketCode|time|staff         time|user|message|unread
    eventName|seat|tier|                                  (1 = unread, 0 = read)
    amount|ticketCode|bookingId
```

Older `#v1` order files (without `bookingId`) and missing optional files are still accepted. If a required
file is missing, damaged or in an old format, the program ignores it and keeps the sample data.
