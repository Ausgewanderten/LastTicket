#!/bin/sh
set -eu

cd "$(dirname "$0")/.."
app="$PWD/build/lastticket"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
mkdir "$work/data"
cp data/demo.txt "$work/data/"
cd "$work"

expect() {
    if ! grep -Fq -- "$1" output; then
        cat output >&2
        echo "Missing: $1" >&2
        exit 1
    fi
}

printf 'LASTTICKET 1 1 0\nEND\n' >demo.ltk
cp demo.ltk tickets.ltk
printf '%s\n' 3 '1 3' 01A y 3 '3 5' 01A y 6 | "$app" >output
expect 'Booked ticket #2.'
printf '%s\n' 4 5 1 6 | "$app" >output
expect '2 active tickets'
expect 'Cancelled ticket #1.'
cp ningbo-tickets.ltk before
printf '%s\n' 3 '1 5' 01A 2 '1 5' n 6 | "$app" >output
expect '1 active tickets'
expect 'Seat unavailable'
expect 'No booking made.'
cmp before ningbo-tickets.ltk

printf '%s\n' 2 '1 5' y 6 | "$app" --demo >output
expect 'Seat changes: 1'
expect '1  Ningbo'
expect '2  Shanghai Hongqiao'
expect '01A   Ningbo -> Wuxi East'
expect '01B   Wuxi East -> Nanjing South'
expect 'Booked ticket #11.'
printf '%s\n' 4 6 | "$app" --demo >output
expect '11 active tickets'
expect 'Ticket #11'
cmp before ningbo-tickets.ltk
printf 'LASTTICKET 1 1 0\nEND\n' | cmp - demo.ltk
cmp demo.ltk tickets.ltk

printf 'broken\n' >ningbo-tickets.ltk
status=0
"$app" </dev/null >output 2>&1 || status=$?
test "$status" -eq 1
expect 'Cannot load ningbo-tickets.ltk'
printf 'broken\n' | cmp - ningbo-tickets.ltk
echo 'PASS  Linux restart, cancellation, conflicts, demo isolation and corrupt save protection'
