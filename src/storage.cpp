#include "storage.hpp"
#include "numbers.hpp"
#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <utility>
#ifdef _WIN32
#include <windows.h>
#endif

namespace rail {
namespace {
bool sameRoute(const Route& a, const Route& b) {
    return a.code == b.code && a.stations == b.stations && a.labels == b.labels;
}

// Accept files saved with either LF or CRLF, including Windows files read on Linux.
bool line(std::istream& in, std::string& value) {
    if (!std::getline(in, value)) return false;
    if (!value.empty() && value.back() == '\r') value.pop_back();
    return true;
}
} // namespace

bool readRoute(std::istream& in, Route& route) {
    Route parsed;
    std::string text;
    if (!line(in, parsed.code) || !line(in, text)) return false;
    std::istringstream seats(text);
    std::string seat;
    while (seats >> seat) parsed.labels.push_back(seat);
    while (line(in, text)) parsed.stations.push_back(text);
    if (in.bad() || !in.eof() || !parsed.valid()) return false;
    route = parsed;
    return true;
}

bool Train::write(std::ostream& out) const {
    // Retain version 1 for the original route and its existing demo fixture.
    const bool original = sameRoute(layout, defaultRoute());
    out << "LASTTICKET " << (original ? 1 : 2) << ' ' << nextId << ' ' << orders.size() << '\n';
    if (!original) {
        out << layout.code << ' ' << legCount() << ' ' << seatCount() << '\n';
        for (const auto& label : layout.labels) out << label << ' ';
        out << '\n';
        for (const auto& station : layout.stations) out << station << '\n';
    }
    for (const auto& ticket : orders) {
        const Plan& plan = ticket.plan;
        out << ticket.id << ' ' << plan.trip.from << ' ' << plan.trip.to;
        for (int seat : plan.path) out << ' ' << layout.labels[seat];
        out << '\n';
    }
    out << "END\n";
    return bool(out);
}

bool Train::read(std::istream& in) {
    std::string tag;
    int version, next, count;
    if (!(in >> tag) || tag != "LASTTICKET" || !readNumber(in, version) ||
        !readNumber(in, next) || !readNumber(in, count) ||
        next < 1 || count > legCount() * seatCount()) return false;

    if (version == 1) {
        if (!sameRoute(layout, defaultRoute())) return false;
    } else if (version == 2) {
        // Compare the entire layout, including station order, before interpreting indices.
        std::string text;
        int savedLegs, savedCount;
        if (!(in >> tag) || tag != layout.code || !readNumber(in, savedLegs) ||
            !readNumber(in, savedCount) ||
            savedLegs != legCount() || savedCount != seatCount() ||
            !line(in, text) || !text.empty() || !line(in, text)) return false;
        std::istringstream savedSeats(text);
        for (const auto& label : layout.labels)
            if (!(savedSeats >> tag) || tag != label) return false;
        if (savedSeats >> tag) return false;
        for (const auto& station : layout.stations)
            if (!line(in, text) || text != station) return false;
    } else return false;

    Train candidate(layout);
    for (int i = 0; i < count; ++i) {
        int id;
        Trip trip;
        if (!readNumber(in, id) || !readNumber(in, trip.from) || !readNumber(in, trip.to) ||
            !trip.valid(legCount()) ||
            id < candidate.nextId || id >= next) return false;
        Plan plan{trip, {}};
        for (int leg = trip.from; leg < trip.to; ++leg) {
            std::string label;
            if (!(in >> label)) return false;
            auto seat = std::find(layout.labels.begin(), layout.labels.end(), label);
            if (seat == layout.labels.end()) return false;
            plan.path.push_back(int(seat - layout.labels.begin()));
        }
        candidate.nextId = id; // cancelled orders leave gaps
        if (!candidate.book(plan)) return false;
    }
    if (!(in >> tag) || tag != "END") return false;
    in >> std::ws;
    if (!in.eof() || in.bad()) return false;
    *this = std::move(candidate);
    nextId = next;
    return true;
}

bool Session::load(Train& train) const {
    errno = 0;
    std::ifstream in(input);
    if (!in && errno == ENOENT) {
        if (missing == Example) in.open("data/demo.txt");
        else return missing == Empty;
    }
    return in && train.read(in);
}

bool Session::save(const Train& train) const {
    const std::string tmp = output + ".tmp";
    std::ofstream out(tmp);
    if (!out || !train.write(out)) return false;
    out.close();
    if (!out) return false;
#ifdef _WIN32
    return MoveFileExA(tmp.c_str(), output.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
#else
    return std::rename(tmp.c_str(), output.c_str()) == 0;
#endif
}
} // namespace rail
