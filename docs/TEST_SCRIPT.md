# 20-step test script for the presentation

Use this script to rehearse the demo. Every step was run against the real program.

**How to read it:** a *path* is the menu numbers you type from the main menu, so `3 > 1` means
`3` (My bookings) then `1` (Book a seat). After each action press **Enter** to return to the submenu,
then `0` to go back to the main menu.

Payment methods: 1 Telebirr, 2 CBE Birr, 3 Bank card, 0 cancel.

| # | Path | Input | Expected result |
|---|------|-------|-----------------|
| 1 | `6 > 3` | `y` | Sample data restored (always start here) |
| 2 | `2 > 1` | - | Both events listed, plus hash table stats |
| 3 | `3` | - | "Please log in or register first" (guests cannot book) |
| 4 | main menu | `abc`, empty Enter, `99`, `-5`, `12abc` | Each shows "Please enter a whole number from 0 to 6", no crash |
| 5 | `1 > 1` | `user1`, `pass123` | "Welcome, user1!" |
| 6 | `3 > 1` | event `1`, seat `1`, payment `1` | **Front seat = 750 ETB**, payment received, e-ticket with code |
| 7 | `3 > 1` | event `1`, seat `5`, payment `0` | "Payment cancelled. Your seats were released." |
| 8 | `3 > 2` | event `1`, `3` seats: `1`, `3`, `4` | "Booking failed ... NO seats were booked" (seat 1 is taken) |
| 9 | `3 > 2` | event `1`, `9` seats: `2 3 4 5 6 7 8 9 10`, payment `2` | Total 4750 ETB (seat 2 is Front). Event is now **SOLD OUT** |
| 10 | `2 > 5` | event `1` | Seat grid: all `[YOU]` |
| 11 | `1 > 1`, `3 > 1` | log in `vip1` / `vip123`; event `1`, answer `y` | "Added to the VIP priority queue" |
| 12 | `1 > 2`, `3 > 1`, `3 > 6` | register `user2` / `pass456` / `n`; event `1`, `y`; then My Waitlists, `0` | "position 1 on the regular waitlist" |
| 13 | `1 > 1`, `3 > 3` | log in `user1`; event `1`, seat `1` | Refund 750 ETB; seat 1 **automatically given to vip1** (VIP first) |
| 14 | `3 > 4` | - | "Cannot undo: seat 1 was already given to someone from the waitlist" |
| 15 | `3 > 3` | event `1`, seat `3` | Seat 3 automatically given to `user2` (regular waitlist) |
| 16 | `3 > 3`, `3 > 4` | cancel seat `4`, then undo | "Undo successful: seat 4 ... is back with 'user1'" |
| 17 | `2 > 5` | event `1` | Grid shows `[XXX]` for seats 1 and 3, `[YOU]` for the rest |
| 18 | `4` | from `1` (Parking) to `7` (VIP Lounge) | BFS: 3 steps, 155 m. Dijkstra: 4 steps, **135 m** |
| 19 | `1 > 1`, `5 > 1`, `5 > 4`, `5 > 3`, `6 > 1` | log in `admin` / `admin123`; add `Ethio Jazz Night`, `Ghion Hotel`, `Concert`, `2026-04-20`, `800`, `25`; then reports; benchmark `2000` | "created with ID 3"; top-selling; revenue 5500 ETB; slow sorts vs fast sorts |
| 20 | `5 > 2`, `5 > 3`, `0`; run the program again | cancel event `1` with `y`; revenue report; exit; start again | Refunds 5500 ETB, revenue 0. After restarting, "Saved data ... loaded" and Rock Concert is still CANCELLED (**auto-save**) |

## Bonus demos (the viva features)

| Path | Input | What to point out |
|------|-------|-------------------|
| `2 > 6` | event `1` | The seat BST drawn sideways, plus pre-, in- and post-order. In-order is always sorted. |
| `6 > 2` | - | Every hash bucket and its chain. Register `abebe` (`1 > 2`), then look again: `abebe -> user1` share bucket 4 = a **collision handled by chaining**. |
| `2 > 4` | sort by price / date / name / sold | Your own **stable merge sort** on real event data. |
| `3 > 5` | - | **My Tickets**: seats, tiers, ticket codes, total paid. |

## Added feature checks

| Path | Input | Expected result |
|------|-------|-----------------|
| `2 > 2` | keyword `Rock`, category blank, dates blank, prices blank, free seats `n`, sort `0` | One match; search prints the filter/sort summary |
| `2 > 2` | keyword blank, category `Concert`, free seats `y`, sort `1` | Only events with free seats, sorted by price with stable merge sort |
| `1 > 3` | current password, new password, confirm | Password changed; log in again with the new password |
| `3 > 7` | - | Tickets saved to `eventpro_tickets_<username>.txt` |
| `3 > 8` | `y` if unread | Inbox lists `[NEW]`/`[READ]` messages; unread alerts are marked read |
| `5 > 4` | event `0`, user blank, action blank, dates blank, export `y` | All orders listed with booking IDs; `eventpro_sales_report.txt` created |
| `5 > 4` | action `CANCEL`, user `user1` | Only refund records for `user1`; totals show refund amount |
| `5 > 3` | a valid ticket code | Ticket verified and marked `USED`; repeating shows "Already checked in" |
| `5 > 7` | event `1`, four blank fields | "Price and seat count are locked" because seats are booked; "No changes made" |
| `5 > 7` | event `2`, blank name/venue/category, date `2026-05-20`, price `1500`, seats `12`, `y` | "Event 2 updated"; saved event line shows the new date, price and seat count |

> Changing the password of a demo account changes it for later steps in the same saved session. Use `Tools > Reset sample data` to restore the original demo passwords.

Ending input with Ctrl+D / Ctrl+Z at any prompt exits cleanly.

