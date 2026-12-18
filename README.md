# Event Ticketing & Seat Reservation System (EventPro)

A small console ticketing app for a presentation. Standard C++17 only.

```sh
g++ -std=c++17 -Wall -Wextra -o EventPro src/main.cpp
./EventPro
```

Or use `./build.sh` / `make run` / `build.bat`.

Demo accounts:

| Username | Password | Role |
|---|---|---|
| `admin` | `admin123` | Admin |
| `vip1` | `vip123` | VIP |
| `user1` | `pass123` | Customer |

Sample events: Rock Concert and Tech Summit. Every run starts fresh; there is no file saving.

## Menus

The **Login / Register** screen is shown first:

```text
1) Login
2) Register
0) Exit
```

After login, the main menu is:

```text
1) List all events
2) Search by name
3) Sort by price (cheapest first)
4) My bookings
5) Admin panel
6) Logout
0) Exit
```

My bookings: Book a seat, Cancel a ticket, Undo last cancel, My tickets, My waitlists.

Admin panel: Add event, Cancel event, Sales/order report.

Removed: seat grid, account submenu, file saving/loading, change password, multi-seat booking,
order history, ticket check-in, top-selling events, category/date/price filters, and extra sort keys.

## DSA concepts

| Concept | File |
|---|---|
| Hash table + chaining for events | `src/dsa/EventHashTable.h` |
| BST for available seats | `src/dsa/SeatBST.h` |
| FIFO waitlist | `src/dsa/WaitlistQueue.h` |
| VIP priority queue / heap | `src/dsa/VIPQueue.h` |
| Undo stack | `src/dsa/UndoStack.h` |
| User hash table | `src/dsa/UserManager.h` |
| Merge sort by cheapest price | `src/dsa/Sorting.h` |

## Files

```text
src/
|-- main.cpp
|-- app/
|   |-- EventManager.h
|   |-- Menus.h
|   `-- UiHelpers.h
`-- dsa/
    |-- EventHashTable.h
    |-- SeatBST.h
    |-- WaitlistQueue.h
    |-- VIPQueue.h
    |-- UndoStack.h
    |-- UserManager.h
    `-- Sorting.h
```

Automated check: `bash tests/run_smoke_test.sh`.
