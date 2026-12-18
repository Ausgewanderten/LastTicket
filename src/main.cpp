#include "train.hpp"
#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#ifdef _WIN32
#include <windows.h>
#endif

namespace {
using namespace rail;
using std::cout;
using std::string;

string ask(const string& prompt) {
    cout << prompt << " > ";
    string line;
    std::getline(std::cin, line);
    return line;
}

bool finished(std::istringstream& input) {
    input >> std::ws;
    return input.eof();
}

void showMap(const Train& train) {
    cout << "\n  LASTTICKET     /     G1024     /     SECOND CLASS\n"
         << "  ----------------------------------------------------------\n";
    for (int i = 0; i <= legs; ++i)
        cout << "  " << i + 1 << "  " << stations[i] << '\n';
    cout << "\n  Leg   01A  01B  01C   01D  01F   | 02A  02B  02C   02D  02F   Free\n";
    for (int i = 0; i < legs; ++i) {
        int free = 0;
        cout << "  " << i + 1 << "-" << i + 2 << "   ";
        for (int s = 0; s < seats; ++s) {
            if (s == 5) cout << " | ";
            if (s % 5 == 3) cout << ' ';
            bool taken = train.owner(i, s) != 0;
            cout << (taken ? "[x]  " : "[ ]  ");
            if (!taken) ++free;
        }
        cout << std::setw(3) << free << '\n';
    }
    cout << "  [ ] Available    [x] Booked    | Next seat row\n";
}

void showPlan(const Plan& plan) {
    cout << "  " << (plan.changes() ? "Seat changes: " + std::to_string(plan.changes())
                                       : "Same seat throughout") << '\n';
    int begin = 0;
    while (begin < int(plan.path.size())) {
        int end = begin + 1;
        while (end < int(plan.path.size()) && plan.path[end] == plan.path[begin]) ++end;
        cout << "    " << labels[plan.path[begin]] << "   " << stations[plan.trip.from + begin]
             << " -> " << stations[plan.trip.from + end] << '\n';
        begin = end;
    }
}

void reserve(Train& train, bool manual) {
    Trip t;
    std::istringstream input(ask("From and to (e.g. 1 5)"));
    if (!(input >> t.from >> t.to) || !finished(input) ||
        t.from < 1 || t.to > legs + 1 || t.from >= t.to) {
        cout << "Invalid route. Enter two increasing station numbers from 1 to 5.\n";
        return;
    }
    --t.from;
    --t.to;
    Plan plan{t, {}};
    if (manual) {
        string label = ask("Seat (e.g. 01A)");
        auto seat = std::find(labels.begin(), labels.end(), label);
        if (seat == labels.end()) {
            cout << "Unknown seat. Use a label from the map.\n";
            return;
        }
        int s = int(seat - labels.begin());
        for (int i = t.from; i < t.to; ++i) {
            if (train.owner(i, s)) {
                cout << "Seat unavailable on " << stations[i] << " -> " << stations[i + 1]
                     << ". Try option 2.\n";
                return;
            }
            plan.path.push_back(s);
        }
    } else {
        plan = Planner().best(train, t);
        if (plan.path.empty()) {
            cout << "Sold out on at least one leg. No booking made.\n";
            return;
        }
    }
    showPlan(plan);
    string answer = ask("Book this itinerary? [y/N]");
    if (answer != "y" && answer != "Y") {
        cout << "No booking made.\n";
        return;
    }
    int id = train.book(plan);
    if (id) cout << "Booked ticket #" << id << ".\n";
    else cout << "Booking rejected.\n";
}

bool save(const Train& train, const string& path) {
    const string tmp = path + ".tmp";
    std::ofstream out(tmp);
    if (!out || !train.write(out)) return false;
    out.close();
    if (!out) return false;
#ifdef _WIN32
    return MoveFileExA(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
#else
    return std::rename(tmp.c_str(), path.c_str()) == 0;
#endif
}

bool load(Train& train, const string& path, bool demo) {
    errno = 0;
    std::ifstream in(path);
    if (!in && errno == ENOENT) {
        if (!demo) return true;
        in.open("data/demo.txt");
    }
    return in && train.read(in);
}
} // namespace

int main(int argc, char** argv) {
    const bool demo = argc == 2 && string(argv[1]) == "--demo";
    if (argc != 1 && !demo) {
        std::cerr << "Usage: lastticket [--demo]\n";
        return 1;
    }
    // Station indices in the old Shanghai route have different meanings.
    const string path = demo ? "ningbo-demo.ltk" : "ningbo-tickets.ltk";
    Train train;
    if (!load(train, path, demo)) {
        std::cerr << "Cannot load " << path << (demo ? " or data/demo.txt" : "")
                  << ". Check permissions and format. File left untouched.\n";
        return 1;
    }
    cout << (demo ? "Demo" : "Local") << " session  /  " << path << "  /  "
         << train.tickets().size() << " active tickets\n";
    showMap(train);
    for (;;) {
        cout << "\n  1  Seat map        2  Find best route   3  Pick a seat\n"
             << "  4  All tickets     5  Cancel ticket     6  Save & exit\n";
        string key = ask("Choice");
        if (!std::cin) {
            if (save(train, path)) return 0;
            std::cerr << "Save failed.\n";
            return 1;
        }
        if (key == "1") showMap(train);
        else if (key == "2" || key == "3") reserve(train, key == "3");
        else if (key == "4") {
            if (train.tickets().empty()) cout << "No active tickets.\n";
            for (const Ticket& ticket : train.tickets()) {
                cout << "Ticket #" << ticket.id << '\n';
                showPlan(ticket.plan);
            }
        } else if (key == "5") {
            int id;
            std::istringstream input(ask("Ticket number to cancel"));
            if ((input >> id) && finished(input) && train.cancel(id))
                cout << "Cancelled ticket #" << id << ".\n";
            else cout << "Invalid or unknown ticket. No changes made.\n";
        } else if (key == "6") {
            if (save(train, path)) {
                cout << "Saved to " << path << ".\n";
                return 0;
            }
            std::cerr << "Save failed. Check disk space and permissions, then retry.\n";
        } else cout << "Choose a number from 1 to 6.\n";
    }
}
