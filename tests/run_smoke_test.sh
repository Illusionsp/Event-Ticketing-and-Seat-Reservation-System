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

echo "1/12 Search and filters"
run search.out '2' '2' 'Rock' '' '' '' '' '' 'n' '0' '' '0' '0'
expect search.out '1 event(s) matched'

echo "2/12 Login, book, e-ticket"
run book.out '1' '1' 'user1' 'pass123' '' '0' '3' '1' '1' '1' '1' '' '5' '' '0' '0'
expect book.out 'Payment of'
expect book.out 'Ticket code'
CODE="$(grep -oE 'EP-[0-9]+-[0-9]+-[0-9A-F]{4}' book.out | head -n 1 || true)"
if [[ -z "$CODE" ]]; then
    echo "FAIL: no ticket code found"
    exit 1
fi

echo "3/12 Admin ticket check-in"
run checkin.out '1' '1' 'admin' 'admin123' '' '0' '4' '3' "$CODE" 'y' '' '0' '0'
expect checkin.out 'Checked in successfully'

echo "4/12 Duplicate check-in blocked"
run duplicate.out '1' '1' 'admin' 'admin123' '' '0' '4' '3' "$CODE" '' '0' '0'
expect duplicate.out 'Already checked in'

echo "5/12 Unread notification on login"
run notify.out '1' '1' 'user1' 'pass123' '' '0' '0'
expect notify.out 'unread notification(s)'
expect notify.out 'checked in'

echo "6/12 Order history with booking IDs"
run history.out '1' '1' 'user1' 'pass123' '' '0' '3' '6' '' '0' '0'
expect history.out 'Order / booking history'
expect history.out 'ORD-'

echo "7/12 Export tickets"
run export.out '1' '1' 'user1' 'pass123' '' '0' '3' '5' 'y' '' '0' '0'
expect export.out 'Saved '
if [[ ! -f eventpro_tickets_user1.txt ]]; then
    echo "FAIL: ticket export file missing"
    exit 1
fi
grep -Fq -- "$CODE" eventpro_tickets_user1.txt

echo "8/12 Admin sales/order report export"
run sales.out '1' '1' 'admin' 'admin123' '' '0' '4' '4' '0' '' '' '' '' 'y' '' '0' '0'
expect sales.out 'SALES / ORDER REPORT'
expect sales.out 'Report saved'
if [[ ! -f eventpro_sales_report.txt ]]; then
    echo "FAIL: sales report file missing"
    exit 1
fi

echo "9/12 Change password"
run password.out '1' '1' 'user1' 'pass123' '' '0' '1' '3' 'pass123' 'pass456' 'pass456' '' '0' '0'
expect password.out 'Password changed'

echo "10/12 Login with new password"
run newlogin.out '1' '1' 'user1' 'pass456' '' '0' '0'
expect newlogin.out 'Welcome, user1'

echo "11/12 Admin edit locked for a booked event"
run lockedit.out '1' '1' 'admin' 'admin123' '' '0' '4' '7' '1' '' '' '' '' '' '0' '0'
expect lockedit.out 'Price and seat count are locked'
expect lockedit.out 'No changes made'

echo "12/12 Admin edits an empty event and saves it"
run edit.out '1' '1' 'admin' 'admin123' '' '0' '4' '7' '2' '' '' '' '2026-05-20' '1500' '12' 'y' '' '0' '0'
expect edit.out 'Event 2 updated'
expect edit.out '3 field(s) changed'
if ! grep -Fq -- 'EVENT|2|Tech Summit|Skylight Hotel|Conference|2026-05-20|1500.00|12|0' eventpro_events.txt; then
    echo "FAIL: edited event was not saved"
    cat eventpro_events.txt
    exit 1
fi

echo "PASS: all 12 smoke checks succeeded"
