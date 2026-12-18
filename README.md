# EventPro - compact presentation version

A short console ticketing system in C++17. Everything lives in `src/main.cpp` so it is
easy to compile on g++, OnlineGDB, Replit, Cxxdroid or CppDroid.

```sh
g++ -std=c++17 -Wall -Wextra -o EventPro src/main.cpp
./EventPro
```

Demo accounts:

| Username | Password | Role |
|---|---|---|
| `admin` | `admin123` | Admin |
| `vip1` | `vip123` | VIP |
| `user1` | `pass123` | Customer |

Sample events: `101` Rock Concert (12 seats, 50 ETB) and `102` Football Final (4 seats, 30 ETB).

## Menu

```text
1) List events
2) Search by name
3) Sort by price / value
4) Check a seat (BST)
5) Buy a ticket
6) Cancel a ticket
7) Undo last cancellation (stack)
8) Join waitlist (FIFO / VIP heap)
9) My tickets
10) Admin panel
0) Log out
```

Admin panel:

```text
1) Add event (hash table)
2) Cancel event
3) Sales/order report
4) Top selling (max-heap)
0) Back
```

## Data structures shown

| Concept | Where in the code |
|---|---|
| Hash table + chaining | `EventTable` (`list<Event> buckets[7]`) |
| Binary search tree | `SeatTree` (available seats only) |
| FIFO queue | `queue<string> waitlist` |
| Priority queue / max-heap | `VIPQueue` |
| Stack | `stack<Booking> cancelHistory` |
| Merge sort | `mergeSortEvents()` |
| Top-selling max-heap | `priority_queue` inside `topSellingScreen()` |

There is no file saving: each run starts with the two sample events. Payments are simulated.
