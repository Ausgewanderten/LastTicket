#include "train.hpp"
#include <algorithm>
#include <climits>
#include <istream>
#include <ostream>

namespace rail {

const std::array<std::string, legs + 1> stations = {{
    "Shanghai Hongqiao", "Suzhou North", "Wuxi East", "Changzhou North", "Nanjing South"
}};
const std::array<std::string, seats> labels = {{
    "01A", "01B", "01C", "01D", "01F", "02A", "02B", "02C", "02D", "02F"
}};

int Plan::changes() const {
    int count = 0;
    for (std::size_t i = 1; i < path.size(); ++i)
        if (path[i] != path[i - 1]) ++count;
    return count;
}

int Train::owner(int leg, int seat) const {
    return occupied.at(leg).at(seat);
}

int Train::book(const Plan& plan) {
    const Trip trip = plan.trip;
    if (!trip.valid() || int(plan.path.size()) != trip.to - trip.from || nextId == INT_MAX)
        return 0;
    // Check every leg first. Even a conflict on the last leg rejects the entire order.
    for (int leg = trip.from; leg < trip.to; ++leg) {
        int seat = plan.path[leg - trip.from];
        if (seat < 0 || seat >= seats || owner(leg, seat) != 0) return 0;
    }
    orders.push_back({nextId, plan});
    for (int leg = trip.from; leg < trip.to; ++leg)
        occupied[leg][plan.path[leg - trip.from]] = nextId;
    return nextId++;
}

bool Train::cancel(int id) {
    auto it = std::find_if(orders.begin(), orders.end(),
                           [id](const Ticket& t) { return t.id == id; });
    if (it == orders.end()) return false;
    for (auto& row : occupied)
        for (int& cell : row)
            if (cell == id) cell = 0;
    orders.erase(it);
    return true;
}

bool Train::write(std::ostream& out) const {
    out << "LASTTICKET 1 " << nextId << ' ' << orders.size() << '\n';
    for (const Ticket& ticket : orders) {
        const Plan& plan = ticket.plan;
        out << ticket.id << ' ' << plan.trip.from << ' ' << plan.trip.to;
        for (int seat : plan.path) out << ' ' << labels[seat];
        out << '\n';
    }
    out << "END\n";
    return bool(out);
}

bool Train::read(std::istream& in) {
    std::string tag;
    int version, next, count;
    if (!(in >> tag >> version >> next >> count) || tag != "LASTTICKET" ||
        version != 1 || next < 1 || count < 0 || count > legs * seats) return false;
    Train candidate;
    for (int i = 0; i < count; ++i) {
        int id;
        Trip trip;
        if (!(in >> id >> trip.from >> trip.to) || !trip.valid() ||
            id < candidate.nextId || id >= next) return false;
        Plan plan{trip, {}};
        for (int leg = trip.from; leg < trip.to; ++leg) {
            std::string label;
            if (!(in >> label)) return false;
            auto seat = std::find(labels.begin(), labels.end(), label);
            if (seat == labels.end()) return false;
            plan.path.push_back(int(seat - labels.begin()));
        }
        candidate.nextId = id; // cancelled orders leave gaps
        if (!candidate.book(plan)) return false;
    }
    if (!(in >> tag) || tag != "END") return false;
    in >> std::ws;
    if (!in.eof() || in.bad()) return false;
    candidate.nextId = next;
    *this = candidate;
    return true;
}

} // namespace rail
