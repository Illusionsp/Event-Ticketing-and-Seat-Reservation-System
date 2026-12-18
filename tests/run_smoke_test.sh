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

expect_before() {
    local file="$1" first="$2" second="$3"
    local first_line second_line
    first_line="$(grep -nFm1 -- "$first" "$file" | cut -d: -f1 || true)"
    second_line="$(grep -nFm1 -- "$second" "$file" | cut -d: -f1 || true)"
    if [[ -z "$first_line" || -z "$second_line" || "$first_line" -ge "$second_line" ]]; then
        echo "FAIL: expected '$first' before '$second' in $file"
        exit 1
    fi
}

echo "1/8 Login screen comes first"
run login.out '0'
expect login.out 'Login / Register'
expect login.out 'Login'
expect login.out 'Register'
expect_not login.out 'List all events'

echo "2/8 Search by name"
run search.out '1' 'user1' 'pass123' '' '2' 'Rock' '' '0'
expect search.out '1 event(s) matched'
expect search.out 'Rock Concert'
expect_not search.out 'Tech Summit'

echo "3/8 Sort by cheapest price"
run sort.out '1' 'user1' 'pass123' '' '3' '' '0'
expect sort.out 'Sorted by price (cheapest first)'
expect_before sort.out 'Rock Concert' 'Tech Summit'

echo "4/8 Book a seat and e-ticket"
run book.out '1' 'user1' 'pass123' '' '4' '1' '1' '1' '1' '' '4' '4' '' '0' '0'
expect book.out 'Payment of'
expect book.out 'Ticket code'
expect book.out 'total paid'

echo "5/8 Cancel and undo"
run undo.out '1' 'user1' 'pass123' '' '4' '1' '1' '1' '1' '' \
    '2' '1' '1' '' '3' '' '4' '' '0' '0'
expect undo.out 'Cancelled seat'
expect undo.out 'Undo successful'
expect undo.out '1 ticket(s), total paid'

echo "6/8 VIP priority waitlist"
run vip.out '1' 'admin' 'admin123' '' \
    '5' '1' 'Tiny' 'Hall' 'Test' '2026-04-01' '10' '1' '' '0' \
    '6' '' '1' 'user1' 'pass123' '' \
    '4' '1' '3' '1' '1' '' '0' \
    '6' '' '1' 'vip1' 'vip123' '' \
    '4' '1' '3' 'y' '' '0' \
    '6' '' '1' 'user1' 'pass123' '' \
    '4' '2' '3' '1' '' '0' \
    '6' '' '1' 'vip1' 'vip123' '' \
    '4' '4' '' '0' '0'
expect vip.out 'VIP priority queue'
expect vip.out "automatically given to 'vip1'"
expect vip.out '1 ticket(s), total paid'

echo "7/8 Sales/order report and cancel event"
run admin.out '1' 'user1' 'pass123' '' '4' '1' '1' '1' '1' '' '0' \
    '6' '' '1' 'admin' 'admin123' '' \
    '5' '3' '0' '' '' '' '' '' '0' \
    '5' '2' '2' 'y' '' '0' '0'
expect admin.out 'SALES / ORDER REPORT'
expect admin.out 'PURCHASE'
expect admin.out 'Event cancelled.'
expect admin.out 'Refunded 0 seat(s)'

echo "8/8 Removed features and no data files"
run menus.out '1' 'admin' 'admin123' '' '1' '' '2' 'Rock' '' '3' '' '4' '0' '5' '0' '6' '' '0'
expect_not menus.out 'Seat grid'
expect_not menus.out 'Main > Account'
expect_not menus.out 'Change password'
expect_not menus.out 'Book multiple'
expect_not menus.out 'Order history'
expect_not menus.out 'Ticket check-in'
expect_not menus.out 'Top-selling'
expect_not menus.out 'save to file'
if find "$TMP" -maxdepth 1 -name 'eventpro_*' | grep -q .; then
    echo "FAIL: data files were created"
    exit 1
fi

echo "PASS: all 8 smoke checks succeeded"
