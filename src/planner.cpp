#include "train.hpp"

namespace rail {

Plan Planner::best(const Train& train, Trip trip) const {
    Plan result{trip, {}};
    if (!trip.valid()) return result;

    // cost[i][s] = minimum remaining changes if leg i uses seat s.
    // At most legs - 1 changes are possible, so legs denotes unreachable.
    int cost[legs][seats];
    int follow[legs][seats];
    for (int i = trip.to - 1; i >= trip.from; --i) {
        for (int s = 0; s < seats; ++s) {
            cost[i][s] = legs;
            if (train.owner(i, s)) continue;
            if (i == trip.to - 1) {
                cost[i][s] = 0;
                continue;
            }
            for (int t = 0; t < seats; ++t) {
                int option = cost[i + 1][t] + (s != t);
                // Strict improvement keeps the first (lowest) seat on ties.
                if (option < cost[i][s]) {
                    cost[i][s] = option;
                    follow[i][s] = t;
                }
            }
        }
    }
    int seat = 0;
    for (int s = 1; s < seats; ++s)
        if (cost[trip.from][s] < cost[trip.from][seat]) seat = s;
    if (cost[trip.from][seat] == legs) return result;
    for (int i = trip.from; i < trip.to; ++i) {
        result.path.push_back(seat);
        if (i + 1 < trip.to) seat = follow[i][seat];
    }
    return result;
}

} // namespace rail
