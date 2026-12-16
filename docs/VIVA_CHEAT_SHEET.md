# Viva cheat sheet

For every feature: what it does in one sentence, the data structure behind it, its time complexity, and one edge case the program handles. Learn this table before the presentation.


| # | Feature | One-sentence explanation | Data structure | Time complexity | Edge case handled |
|---|---------|-------------------------|----------------|-----------------|-------------------|
| 1 | Event registration | Events are stored in an 11-bucket hash table using `id % 11`, with collisions chained in linked lists. | Hash table + chaining | O(1) average, O(n) worst | Duplicate event ID is rejected |
| 2 | Seat availability search | Each event's seats are a balanced BST keyed by seat number. | BST | O(log n) | Seat number that doesn't exist → "taken/invalid", no crash |
| 3 | Sold-out waitlist | Regular users wait in a FIFO linked-list queue; the first to join gets the next free seat. | Queue | O(1) enqueue/dequeue | Same user cannot join twice |
| 4 | Undo last cancellation | Each cancellation is pushed onto a stack; undo pops it and re-books the seat. | Stack | O(1) push/pop | Undo fails safely if the seat already went to a waitlisted user |
| 5 | VIP priority booking | Sold-out VIPs wait in a max-heap ordered by tickets bought, and are served before the regular queue. | Priority queue (heap) | O(log n) push/pop | Equal priority → earlier join wins (fairness) |
| 6 | Browse by category | Walks every chain and keeps events whose category matches (case-insensitive). | Linked-list chains / linear search | O(n) | "concert" matches "Concert" |
| 7 | Top-selling events | Pushes (ticketsSold, id) into `std::priority_queue` and pops the top 5. | Max-heap | O(n log n) | Cancelled events are excluded; ties go to lower ID |
| 8 | User accounts | Accounts stored in a hash table keyed by username using the djb2 string hash; passwords are stored only as a salted hash. | Hash table (string key) | O(1) average | Taken or invalid username/password rejected |
| 9 | Multiple seat booking | Checks every requested seat first, then books all of them, or none. | BST (atomic batch) | O(k log n) | Repeated seat (e.g. 3, 3) rejects the whole batch |
| 10 | Date-range search | Sorts events by date and filters with a linear scan, stopping early once past the end date. | Sorting + linear search | O(n log n) | Reversed dates are swapped; invalid dates like 2026-02-30 rejected |
| 11 | Revenue report | Traverses the whole hash table and sums each event's revenue. | Hash table traversal | O(n) | Cancelled events show 0 revenue, marked (X) |
| 12 | Bulk event cancellation | Refunds every seat, clears both queues and removes that event's undo records. | BST + queue + heap + stack | O(n + w + u) | Stale undo records removed so undo can't revive a cancelled event |
| 13 | File I/O + auto-save | Saves users and events (seats, waitlists) to `|`-separated text files after every change and loads them at startup. | ofstream / ifstream | O(total records) | Damaged, missing or old-format file → current data kept, no leak |
| 14 | Visual seat grid | Nested loops draw 10 seats per row, looking up each seat in the BST. | BST lookups | O(n log n) | Last row can be partial (e.g. 25 seats) |
| 15 | Robust input validation | Every number is read as a full line and parsed with stringstream, looping until valid. | — | O(length of input) | "abc", empty Enter, "12abc", -5, huge numbers, Ctrl+D |
| 16 | Polished console UI | ANSI color helpers and padded columns make aligned, colored tables. | — | O(1) per cell | Long names are cut to fit the column |
| 17 | Venue navigation | BFS finds the route with the fewest stops; Dijkstra finds the shortest distance. | Weighted graph (adjacency list) | BFS O(V+E), Dijkstra O((V+E) log V) | Same start and end; unreachable location handled |
| 18 | Sorting benchmark | Runs five sorts on the same random data and times them with `std::chrono`. | Arrays (vectors) | O(n²) vs O(n log n) | Each sort gets a fresh copy; result verified with `isSorted` |
| 19 | Undo history | One global stack keeps records from all events, shown newest first. | Stack | O(n) to display | Only the owner (or admin) can undo the top record |
| 20 | Seat tree view | Draws the seat BST sideways and prints pre-, in- and post-order and the height. | BST | O(n) | Trees over 63 seats are not drawn, only the traversals |
| 21 | Hash table inspector | Prints every bucket and its linked-list chain for events and users. | Hash table + chaining | O(n) | Empty buckets shown; collisions highlighted |
| 22 | Sort events | Merge sort on real events by price, date, name or tickets sold. | Merge sort | O(n log n) | Stable: equal keys keep ID order |
| 23 | My Tickets | Walks every event, collects your seats from each BST, totals the cost. | Hash table + BST traversal | O(E · n) | Shows waitlist position even with zero tickets |
| 24 | Seat price tiers | Front 20% of seats cost 1.5 x base price; refunds and revenue use each seat's real price. | Arithmetic on BST seat numbers | O(1) per seat | Even a 1-seat event has at least 1 Front seat |
| 25 | Seat hold + payment | Seats are held (booked) first, then released if payment is cancelled or takes over 120 s. | BST + std::chrono | O(log n) per seat | Expired or cancelled payment frees seats, no revenue recorded |
| 26 | E-ticket codes | Code = event, seat + 4 hex characters from a hash of user, event and seat. | Hash function | O(length) | Same ticket always gives the same code |
| 27 | My Waitlists | Shows your place and lets you leave the FIFO queue or rebuild the VIP heap without you. | Queue + heap | O(n) | Leaving keeps everyone else's order and priority |
| 28 | Order history | Stores purchases, refunds and waitlist assignments with booking IDs and ticket codes. | Dynamic array (`vector`) | O(n) to display | Refunds are negative amounts; net paid is summed |
| 29 | Enhanced event search | Filters by keyword, category, date, price and availability, then optionally sorts. | Linear scan + merge sort | O(n) or O(n log n) | Reversed dates and min/max prices are swapped |
| 30 | Ticket check-in | Admin verifies a code and marks it used; a hash map blocks duplicate check-ins. | Hash map + BST | O(1) + O(log n) | Refund removes the old check-in so a reissued ticket is valid |
| 31 | Notifications | Unread messages appear on login; a full inbox shows new and read alerts. | Dynamic array (`vector`) | O(n) | Login marks unread messages read and saves them |
| 32 | Ticket export | Writes the logged-in user's tickets, ticket codes and USED status to a text file. | File stream + BST traversal | O(E · n) | Zero tickets still creates a valid file |
| 33 | Sales/order report | Admin filters all order records and exports totals, refunds and net sales. | Dynamic array (`vector`) | O(n) | No matches prints a message instead of crashing |
| 34 | Change password | Verifies the old password, then stores a new salted hash for the user. | Hash table + hash function | O(1) average | Invalid or mismatched new password is rejected |
| 35 | Admin edit event | Admin changes event details; price/seat count are locked once tickets or waiters exist. | Hash lookup + optional BST rebuild | O(1) find, O(n) rebuild | Blank fields keep old values; booked users are notified |

