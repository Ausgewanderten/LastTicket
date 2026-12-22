#include "storage.hpp"
#include <fstream>
#include <iostream>
#include <sstream>

using namespace rail;
namespace {
const int legs = int(defaultRoute().stations.size()) - 1;
const int seats = int(defaultRoute().labels.size());
int passed = 0, failed = 0;

void check(bool success, const char* name) {
    if (success) ++passed;
    else ++failed;
    std::cout << (success ? "PASS  " : "FAIL  ") << name << '\n';
}

std::string dump(const Train& train) {
    std::ostringstream out;
    train.write(out);
    return out.str();
}

// Count free pairs directly on the resulting map, without using the DP recurrence.
int pairsLeft(const Train& train, Trip trip, const std::vector<int>& path) {
    int count = 0;
    for (int s = 0; s < train.seatCount(); ++s) {
        bool previous = false;
        for (int i = 0; i < train.legCount(); ++i) {
            bool used = i >= trip.from && i < trip.to && path[i - trip.from] == s;
            bool free = !used && !train.owner(i, s);
            if (previous && free) ++count;
            previous = free;
        }
    }
    return count;
}

// Visit paths in ascending seat order, retaining the first on an exact tie.
void enumerate(const Train& train, Trip trip, std::vector<int>& path,
               int changes, int& best, int& remaining, std::vector<int>& answer) {
    const int leg = trip.from + int(path.size());
    if (leg == trip.to) {
        int pairs = pairsLeft(train, trip, path);
        if (changes < best || (changes == best && pairs > remaining)) {
            best = changes;
            remaining = pairs;
            answer = path;
        }
        return;
    }
    for (int s = 0; s < train.seatCount(); ++s) {
        if (train.owner(leg, s)) continue;
        int extra = !path.empty() && path.back() != s;
        path.push_back(s);
        enumerate(train, trip, path, changes + extra, best, remaining, answer);
        path.pop_back();
    }
}

bool crossCheck() {
    // All 2^12 occupancy patterns for the first three seats. Block the other seven.
    for (int mask = 0; mask < (1 << (3 * legs)); ++mask) {
        Train train;
        for (int i = 0; i < legs; ++i)
            for (int s = 0; s < seats; ++s)
                if (s >= 3 || (mask & (1 << (i * 3 + s))))
                    if (!train.book({{i, i + 1}, {s}})) return false;
        for (int from = 0; from < legs; ++from) {
            for (int to = from + 1; to <= legs; ++to) {
                int best = 100, remaining = -1;
                std::vector<int> path, expected;
                enumerate(train, {from, to}, path, 0, best, remaining, expected);
                if (Planner().best(train, {from, to}).path != expected) {
                    std::cerr << "Mismatch at mask " << mask << ", " << from << " -> " << to << '\n';
                    return false;
                }
            }
        }
    }
    return true;
}
} // namespace

int main() {
    Planner planner;
    Train train;
    bool empty = train.tickets().empty();
    for (int i = 0; i < legs; ++i)
        for (int s = 0; s < seats; ++s) empty = empty && train.owner(i, s) == 0;
    check(empty, "New train has 40 free seat-legs");
    check(planner.best(train, {0, 4}).path == std::vector<int>({0, 0, 0, 0})
          && train.tickets().empty(), "Preview chooses 01A and changes nothing");
    check(train.book({{2, 4}, {0, 0}}) == 1, "Book 01A for the second half");
    std::string before = dump(train);
    check(!train.book({{0, 3}, {0, 0, 0}}) && dump(train) == before && !train.owner(0, 0)
          && !train.owner(1, 0), "Late conflict leaves earlier legs free");
    check(train.book({{0, 2}, {0, 0}}) == 2, "Reuse 01A up to the shared station");
    before = dump(train);
    check(!train.book({{1, 1}, {}}) && !train.book({{4, 2}, {}})
          && !train.book({{-1, 1}, {0, 0}}) && !train.book({{0, 5}, {}})
          && !train.book({{0, 1}, {10}}) && !train.book({{0, 1}, {-1}})
          && !train.book({{0, 2}, {0}}) && planner.best(train, {3, 2}).path.empty()
          && dump(train) == before, "Reject malformed trips, seats and paths");
    check(!train.cancel(99) && dump(train) == before, "Unknown cancellation is harmless");
    check(train.cancel(1) && train.owner(1, 0) == 2 && !train.owner(2, 0)
          && !train.cancel(1), "Cancel only the chosen ticket");
    train.book({{2, 3}, {9}});
    train.cancel(3);
    Train restored;
    std::istringstream archive(dump(train));
    check(restored.read(archive) && dump(restored) == dump(train) && restored.owner(0, 0) == 2
          && restored.book({{2, 3}, {9}}) == 4, "Reload occupancy and preserve ID gaps");
    before = dump(restored);
    bool safe = true;
    for (const char* data : {"LASTTICKET 1 2 1 1 0+1 01A END",
                             "LASTTICKET 1 3 2 1 0 1 01A 2 0 1 01A END",
                             "LASTTICKET 1 2 1 1 0 2 01A", "LASTTICKET 1 1 0 END extra",
                             "LASTTICKET 1 3 1 1 0 1 99Z END", "LASTTICKET 1 1 1 1 0 1 01A END",
                             "LASTTICKET 1 3 2 1 0 1 01A 1 0 1 01B END"}) {
        std::istringstream bad(data);
        safe = safe && !restored.read(bad) && dump(restored) == before;
    }
    check(safe, "Reject seven corrupt archives without replacing the current train");
    Train full;
    for (int s = 0; s < seats - 1; ++s) full.book({{1, 2}, {s}});
    Plan last = planner.best(full, {0, 4});
    check(last.path == std::vector<int>({9, 9, 9, 9}) && full.book(last) == 10,
          "Choose the last through seat over a lower-numbered partial seat");
    check(planner.best(full, {0, 4}).path.empty() && !planner.best(full, {2, 4}).path.empty(),
          "Sold-out leg only blocks journeys that cross it");
    Train sample;
    std::ifstream demo("data/demo.txt");
    check(sample.read(demo), "Load the demonstration from disk");
    Plan split = planner.best(sample, {0, 4});
    check(split.changes() == 1 && split.path == std::vector<int>({0, 0, 1, 1})
          && sample.book(split) == 11, "One change at Wuxi East on order 11");
    check(sample.cancel(11) && !sample.owner(0, 0) && !sample.owner(3, 1)
          && sample.owner(3, 0) == 6, "Release both halves without touching order 6");
    check(crossCheck(), "DP vs exhaustive search: 4096 layouts x 10 journeys");
    Train shortTrip;
    shortTrip.book({{1, 4}, {1, 1, 1}});
    Plan local = planner.best(shortTrip, {0, 1});
    check(local.path == std::vector<int>({1}) && shortTrip.book(local)
          && planner.best(shortTrip, {0, 4}).path == std::vector<int>({0, 0, 0, 0}),
          "Use a short gap before taking a through seat");
    Route route;
    std::istringstream layout("R7\r\nA B\r\nOne\r\nTwo\r\nThree\r\n");
    check(readRoute(layout, route) && route.labels.size() == 2 && route.stations.size() == 3,
          "Read a custom route with Windows line endings");
    Train regional(route);
    regional.book({{0, 1}, {1}});
    regional.book({{1, 2}, {0}});
    Plan transfer = planner.best(regional, {0, 2});
    check(transfer.path == std::vector<int>({0, 1}) && regional.book(transfer) == 3
          && !regional.book({{0, 3}, {0, 0, 0}}), "Custom route bounds and forced change");
    Train copy(route);
    std::istringstream stored(dump(regional));
    check(copy.read(stored) && dump(copy) == dump(regional) && copy.owner(1, 1) == 3,
          "Round trip a custom route archive");
    route.stations[1] = "Different";
    Train changed(route);
    std::istringstream incompatible(dump(regional)), legacy(dump(train));
    check(!changed.read(incompatible) && !changed.read(legacy) && changed.tickets().empty(),
          "Reject mismatched station names and unrelated legacy data");
    bool invalid = true;
    for (const char* text : {"R1\nA A\nX\nY", "R1\nA\nX", "R1\nA\nX\nX",
                             "../X\nA\nX\nY", "R1\n\nX\nY"}) {
        std::istringstream file(text);
        invalid = invalid && !readRoute(file, route);
    }
    check(invalid, "Reject duplicate seats, missing or repeated stations and bad codes");
    Train express({"E1", {"A", "B", "C", "D", "E", "F"}, {"L", "R"}});
    for (int i = 0; i < 5; ++i) express.book({{i, i + 1}, {i % 2}});
    check(planner.best(express, {0, 5}).changes() == 4,
          "Four changes are possible on a five-leg line");
    std::cout << passed << " passed, " << failed << " failed\n";
    return failed ? 1 : 0;
}
