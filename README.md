# Event Ticketing & Seat Reservation System (EventPro)

A desktop ticketing app for a presentation, written in C++17 with the X11
library ( no console UI).

```sh
make          # build
make run      # build and start the GUI
# or
./build.sh
```

On Debian/Ubuntu the only build dependency is `g++` and `libx11-dev`.

Demo accounts:

| Username | Password | Role |
|---|---|---|
| `admin` | `admin123` | Admin |
| `user1` | `pass123` | Customer |
| `user2` | `pass123` | Customer |

Sample events: Rock Concert and Tech Summit. Every run starts fresh; there is no file saving.

## Features

- **Login / Register / Logout** with Admin and Customer roles.
- **Events**: table of all events with hash-chain stats, search by name,
  merge sort by cheapest price.
- **Booking**: choose an event and seat (0 = first free seat), front-seat pricing,
  checkout with 3 simulated payment methods (Telebirr, CBE Birr, Bank card),
  and an e-ticket with ticket code.
- **Cancellation**: refund to the original payment method, plus automatic
  waitlist promotion (FIFO) when a seat frees up.
- **Waitlist**: join from a sold-out event, view your waitlists and leave one.
- **Undo**: stack (LIFO) of cancellations, newest first, top 5 shown;
  admin can undo another user's cancellation.
- **My tickets**: your seats, tiers, prices, ticket codes and total paid.
- **Admin panel**: add event with validation, cancel event with refunds for
  every booked seat, filtered sales/order report with totals.

## Project files

| File | Contents |
|---|---|
| `algorithms/EventHashTable.h` | 1. Hash table with separate chaining for events (11 buckets) |
| `algorithms/SeatTree.h` | 2. Binary search tree (BST) of seats |
| `algorithms/WaitlistQueue.h` | 3. FIFO queue for waitlists |
| `algorithms/UndoStack.h` | 4. LIFO stack for undo records |
| `algorithms/MergeSort.h` | 5. Merge sort by price (cheapest first) |
| `ui/core.h` | Other concepts: plain helpers, accounts, pricing, orders, shared state, waitlist promotion |
| `ui/gui.cpp` | GUI concepts: X11 window, drawing, buttons, fields, screens and `main()` |
| `Makefile` | `make` / `make run` / `make clean` |
| `build.sh` | Compile and start in one step |
| `README.md` | This file |

## DSA concepts

| Concept | Where |
|---|---|
| Hash table + chaining for events | `EventTable` in `algorithms/EventHashTable.h` |
| BST for seats | `SeatTree` / `SeatNode` in `algorithms/SeatTree.h` |
| FIFO waitlist | `WaitlistQueue` (used as `Event::waitlist`) in `algorithms/WaitlistQueue.h` |
| Undo stack | `UndoStack` (used as `undoStack`) in `algorithms/UndoStack.h` |
| Merge sort by cheapest price | `mergeSortByPrice` in `algorithms/MergeSort.h` |
| Accounts | `map<string, UserAccount> users` in `ui/core.h` |
| Waitlist auto-promotion | `promoteNextWaiting` in `ui/core.h` |
