#include "train.hpp"
#include <algorithm>
#include <climits>
#include <set>
#include <stdexcept>

namespace rail {

const Route& defaultRoute() {
    static const Route route{
        "G1024",
        {"Ningbo", "Shanghai Hongqiao", "Wuxi East", "Changzhou North", "Nanjing South"},
        {"01A", "01B", "01C", "01D", "01F", "02A", "02B", "02C", "02D", "02F"}
    };
    return route;
}

bool Route::valid() const {
    const char* alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    if (code.empty() || code.size() > 16 || code.find_first_not_of(alphabet) != std::string::npos ||
        stations.size() < 2 || stations.size() > 100 || labels.empty() || labels.size() > 200)
        return false;
    std::set<std::string> names, ids;
    for (const auto& name : stations)
        if (name.empty() || name.size() > 100 || name.front() == ' ' || name.back() == ' ' ||
            name.find_first_of("\n\r\t") != std::string::npos || !names.insert(name).second)
            return false;
    for (const auto& label : labels)
        if (label.empty() || label.size() > 8 || label.find_first_not_of(alphabet) != std::string::npos ||
            !ids.insert(label).second) return false;
    return true;
}

Train::Train(const Route& route) : layout(route), nextId(1) {
    if (!layout.valid()) throw std::invalid_argument("Invalid route layout");
    occupied.assign(legCount(), std::vector<int>(seatCount(), 0));
}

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
    if (!trip.valid(legCount()) || plan.path.size() != std::size_t(trip.to - trip.from) ||
        nextId == INT_MAX)
        return 0;
    // Check every leg first. Even a conflict on the last leg rejects the entire order.
    for (int leg = trip.from; leg < trip.to; ++leg) {
        int seat = plan.path[leg - trip.from];
        if (seat < 0 || seat >= seatCount() || owner(leg, seat) != 0) return 0;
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
    // The ticket already tells us exactly which cells this order owns.
    int leg = it->plan.trip.from;
    for (int seat : it->plan.path) {
        occupied[leg][seat] = 0;
        ++leg;
    }
    orders.erase(it);
    return true;
}

} // namespace rail
