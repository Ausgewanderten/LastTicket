#pragma once

#include <iosfwd>
#include <string>
#include <vector>

namespace rail {

struct Route {
    std::string code;
    std::vector<std::string> stations;
    std::vector<std::string> labels;
    bool valid() const;
};

const Route& defaultRoute();

// Stations and seat indices are zero-based. A trip covers [from, to).
struct Trip {
    int from, to;
    bool valid(int legs) const { return 0 <= from && from < to && to <= legs; }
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
    explicit Train(const Route& route = defaultRoute());
    const Route& route() const { return layout; }
    int legCount() const { return int(layout.stations.size()) - 1; }
    int seatCount() const { return int(layout.labels.size()); }
    int owner(int leg, int seat) const; // zero means free
    const std::vector<Ticket>& tickets() const { return orders; }
    int book(const Plan& plan); // zero on rejection
    bool cancel(int id);
    bool write(std::ostream& out) const;
    bool read(std::istream& in);
private:
    Route layout;
    int nextId;
    std::vector<Ticket> orders;
    std::vector<std::vector<int>> occupied;
};

class Planner {
public:
    // Returns an empty path when no route exists.
    Plan best(const Train& train, Trip trip) const;
};

} // namespace rail
