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

cp ningbo-demo.ltk old-demo
if "$app" --demo-resume </dev/null >output 2>&1; then exit 1; fi
expect 'Cannot load rehearsal.ltk'
printf '%s\n' 2 '1+5' 3 '1,5' 2 '1 5 3' 2 'abc' 2 '1 1' 2 '5 1' 2 '1 +5' \
    2 '1 99999999999999' 5 '+1' 2 '  1   5  ' y 6 | "$app" --demo-fresh >output
test "$(grep -c 'Invalid route' output)" -eq 8
expect 'Invalid or unknown ticket'
expect '10 active tickets'
expect 'Booked ticket #11.'
printf '%s\n' 4 5 11 5 11 6 | "$app" --demo-resume >output
expect '11 active tickets'
expect 'Ticket #11'
expect 'Cancelled ticket #11.'
expect 'Invalid or unknown ticket'
printf '%s\n' 2 '1 5' y 6 | "$app" --demo-fresh >output
expect 'Booked ticket #11.'
cmp old-demo ningbo-demo.ltk
cmp before ningbo-tickets.ltk
echo 'PASS  Strict input and isolated fresh/resume rehearsal'

printf 'R200\nA B\nWest Lake\nRiver Park\nEast Gate\nHarbor\n' >custom.route
printf '%s\n' 3 '2 4' B y 2 '1 2' y 6 | "$app" --route custom.route >output
expect 'B   West Lake -> River Park'
printf '%s\n' 2 '1 4' n 6 | "$app" --route custom.route >output
expect '2 active tickets'
expect 'A   West Lake -> Harbor'
cp route-R200.ltk stored
printf 'R200\nB A\nWest Lake\nRiver Park\nEast Gate\nHarbor\n' >custom.route
if "$app" --route custom.route </dev/null >output 2>&1; then exit 1; fi
expect 'Cannot load route-R200.ltk'
cmp stored route-R200.ltk
echo 'PASS  Custom line, preserved through seat and incompatible archive protection'

printf 'broken\n' >ningbo-tickets.ltk
status=0
"$app" </dev/null >output 2>&1 || status=$?
test "$status" -eq 1
expect 'Cannot load ningbo-tickets.ltk'
printf 'broken\n' | cmp - ningbo-tickets.ltk
echo 'PASS  Linux restart, cancellation, conflicts, demo isolation and corrupt save protection'
