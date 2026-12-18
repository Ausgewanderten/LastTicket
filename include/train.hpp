#pragma once

#include <array>
#include <iosfwd>
#include <string>
#include <vector>

namespace rail {

constexpr int legs = 4;
constexpr int seats = 10;
extern const std::array<std::string, legs + 1> stations;
extern const std::array<std::string, seats> labels;

// Stations and seat indices are zero-based. A trip covers [from, to).
struct Trip {
    int from, to;
    bool valid() const { return 0 <= from && from < to && to <= legs; }
};

struct Plan {
    Trip trip;
    std::vector<int> path; // one seat per leg, starting at trip.from
    int changes() const;
};

struct Ticket {
    int id;
    Plan plan;
};

class Train {
public:
    Train() : nextId(1) {}
    int owner(int leg, int seat) const; // zero means free
    const std::vector<Ticket>& tickets() const { return orders; }
    int book(const Plan& plan); // zero on rejection
    bool cancel(int id);
    bool write(std::ostream& out) const;
    bool read(std::istream& in);
private:
    int nextId;
    std::vector<Ticket> orders;
    std::array<std::array<int, seats>, legs> occupied{};
};

class Planner {
public:
    // Returns an empty path when no route exists.
    Plan best(const Train& train, Trip trip) const;
};

} // namespace rail
