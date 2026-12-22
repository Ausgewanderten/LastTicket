#include "train.hpp"
#include <utility>

namespace rail {

Plan Planner::best(const Train& train, Trip trip) const {
    Plan result{trip, {}};
    const int legs = train.legCount(), seats = train.seatCount();
    if (!trip.valid(legs)) return result;

    // Minimize changes first, then the number of adjacent free pairs lost.
    // A pair means the same seat available on two consecutive legs.
    using Score = std::pair<int, int>;
    const Score unreachable{legs, 0};
    std::vector<std::vector<Score>> cost(legs, std::vector<Score>(seats, unreachable));
    std::vector<std::vector<int>> follow(legs, std::vector<int>(seats, -1));
    for (int i = trip.to - 1; i >= trip.from; --i) {
        for (int s = 0; s < seats; ++s) {
            if (train.owner(i, s)) continue;
            if (i == trip.to - 1) {
                // Count a pair across the destination if the seat stays free beyond it.
                cost[i][s] = {0, trip.to < legs && !train.owner(trip.to, s)};
                continue;
            }
            for (int t = 0; t < seats; ++t) {
                if (cost[i + 1][t] == unreachable) continue;
                Score option = cost[i + 1][t];
                if (s == t) {
                    ++option.second; // one shared pair
                } else {
                    ++option.first;
                    // Switching can break a pair for either seat at this boundary.
                    if (!train.owner(i + 1, s)) ++option.second;
                    if (!train.owner(i, t)) ++option.second;
                }
                if (option < cost[i][s]) {
                    cost[i][s] = option;
                    follow[i][s] = t;
                }
            }
        }
    }
    int seat = -1;
    Score best = unreachable;
    for (int s = 0; s < seats; ++s) {
        Score option = cost[trip.from][s];
        if (option == unreachable) continue;
        if (trip.from > 0 && !train.owner(trip.from - 1, s)) ++option.second;
        if (option < best) {
            best = option;
            seat = s;
        }
    }
    if (seat == -1) return result;
    for (int i = trip.from; i < trip.to; ++i) {
        result.path.push_back(seat);
        seat = follow[i][seat];
    }
    return result;
}

} // namespace rail
