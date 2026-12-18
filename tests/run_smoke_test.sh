#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

BINARY="$TMP/EventPro"
echo "Building EventPro..."
g++ -std=c++17 -Wall -Wextra -pedantic -o "$BINARY" "$ROOT/src/main.cpp"
cd "$TMP"

run() {
    local out="$1"; shift
    printf '%s\n' "$@" | "$BINARY" >"$out"
}

expect() {
    local file="$1"
    local text="$2"
    if ! grep -Fq -- "$text" "$file"; then
        echo "FAIL: expected to find: $text"
        tail -n 40 "$file"
        exit 1
    fi
}

expect_not() {
    local file="$1"
    local text="$2"
    if grep -Fq -- "$text" "$file"; then
        echo "FAIL: expected NOT to find: $text"
        exit 1
    fi
}

echo "1/7 Search by name"
run search.out '1' 'user1' 'pass123' '2' 'Rock' '' '0'
expect search.out '1 event(s) matched'
expect search.out '#101 Rock Concert'

echo "2/7 Sort by price"
run sort.out '1' 'user1' 'pass123' '3' '1' '' '0'
expect sort.out 'Sorted.'
expect sort.out '#102 Football Final'
expect sort.out '#101 Rock Concert'

echo "3/7 Buy ticket"
run buy.out '1' 'user1' 'pass123' '5' '101' '1' 'y' '' '9' '' '0'
expect buy.out 'Ticket #1000 booked'
expect buy.out 'Ticket #1000 | Rock Concert'

echo "4/7 Cancel and undo"
run undo.out '1' 'user1' 'pass123' '5' '101' '1' 'y' '' '6' '1000' '' '7' '' '9' '' '0'
expect undo.out 'cancelled. 50 ETB refunded.'
expect undo.out 'Undone! Ticket #1000'
expect undo.out 'Cancellations available to undo: 0'

echo "5/7 VIP priority waitlist promotion"
run vip.out '1' 'admin' 'admin123' '10' '1' '200' 'Tiny' 'Hall' '1' '10' '' '0' '0' \
    '1' 'user1' 'pass123' '5' '200' '1' 'y' '' '0' \
    '1' 'vip1' 'vip123' '8' '200' '' '0' \
    '1' 'user1' 'pass123' '6' '1000' '' '0' \
    '1' 'vip1' 'vip123' '9' '' '0'
expect vip.out 'Added to the VIP priority heap'
expect vip.out 'VIP vip1 got the seat first'
expect vip.out 'Ticket #1001 booked for vip1'

echo "6/7 Sales/order report"
run sales.out '1' 'user1' 'pass123' '5' '101' '1' 'y' '' '0' \
    '1' 'admin' 'admin123' '10' '3' '' '0' '0'
expect sales.out 'SALES / ORDER REPORT'
expect sales.out 'BUY'
expect sales.out 'Net:'

echo "7/7 Cancel event"
run cancel.out '1' 'admin' 'admin123' '10' '2' '102' 'y' '' '0' '0' \
    '1' 'user1' 'pass123' '1' '' '0'
expect cancel.out 'Event cancelled. 0 ticket(s) refunded.'
expect_not cancel.out '#102 Football Final'
expect cancel.out '#101 Rock Concert'

echo "PASS: all 7 smoke checks succeeded"
