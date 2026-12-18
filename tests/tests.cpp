#include "train.hpp"
#include <fstream>
#include <iostream>
#include <sstream>

using namespace rail;
namespace {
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

// Independent oracle: enumerate all legal paths in ascending seat order.
void enumerate(const Train& train, Trip trip, std::vector<int>& path,
               int changes, int& best, std::vector<int>& answer) {
    const int leg = trip.from + int(path.size());
    if (leg == trip.to) {
        if (changes < best) {
            best = changes;
            answer = path;
        }
        return;
    }
    for (int s = 0; s < seats; ++s) {
        if (train.owner(leg, s)) continue;
        int extra = !path.empty() && path.back() != s;
        path.push_back(s);
        enumerate(train, trip, path, changes + extra, best, answer);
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
                int best = 100;
                std::vector<int> path, expected;
                enumerate(train, {from, to}, path, 0, best, expected);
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
    for (const char* data : {"LASTTICKET 1 3 2 1 0 1 01A 2 0 1 01A END",
                             "LASTTICKET 1 2 1 1 0 2 01A", "LASTTICKET 1 1 0 END extra",
                             "LASTTICKET 1 3 1 1 0 1 99Z END", "LASTTICKET 1 1 1 1 0 1 01A END",
                             "LASTTICKET 1 3 2 1 0 1 01A 1 0 1 01B END"}) {
        std::istringstream bad(data);
        safe = safe && !restored.read(bad) && dump(restored) == before;
    }
    check(safe, "Reject six corrupt archives without replacing the current train");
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
    std::cout << passed << " passed, " << failed << " failed\n";
    return failed ? 1 : 0;
}
