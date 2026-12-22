#include "storage.hpp"
#include "numbers.hpp"
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>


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

void showMap(const Train& train) {
    const Route& route = train.route();
    cout << "\n  LASTTICKET     /     " << route.code << "     /     SEAT MAP\n"
         << "  ----------------------------------------------------------\n";
    for (int i = 0; i <= train.legCount(); ++i)
        cout << "  " << i + 1 << "  " << route.stations[i] << '\n';

    // Keep a wide carriage readable on a small terminal.
    int width = 5;
    for (const auto& label : route.labels) width = std::max(width, int(label.size()) + 1);
    const int block = std::min(10, 60 / width);
    std::vector<int> freeSeats(train.legCount(), 0);
    for (int i = 0; i < train.legCount(); ++i)
        for (int s = 0; s < train.seatCount(); ++s)
            if (!train.owner(i, s)) ++freeSeats[i];
    cout << "\n  [ ] Available    [x] Booked    Free = total across all seats\n";
    for (int start = 0; start < train.seatCount(); start += block) {
        int end = std::min(start + block, train.seatCount());
        cout << "\n  " << std::left << std::setw(8) << "Leg" << std::right;
        for (int s = start; s < end; ++s) cout << std::setw(width) << route.labels[s];
        cout << "  Free\n";
        for (int i = 0; i < train.legCount(); ++i) {
            string leg = std::to_string(i + 1) + "-" + std::to_string(i + 2);
            cout << "  " << std::left << std::setw(8) << leg << std::right;
            for (int s = start; s < end; ++s)
                cout << std::setw(width) << (train.owner(i, s) ? "[x]" : "[ ]");
            cout << std::setw(6) << freeSeats[i] << '\n';
        }
    }
}

void showPlan(const Route& route, const Plan& plan) {
    const auto& labels = route.labels;
    const auto& stations = route.stations;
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
    string extra;
    if (!readNumber(input, t.from) || !readNumber(input, t.to) || (input >> extra) ||
        t.from < 1 || t.to > train.legCount() + 1 || t.from >= t.to) {
        cout << "Invalid route. Enter two increasing station numbers from 1 to "
             << train.legCount() + 1 << " separated by spaces.\n";
        return;
    }
    --t.from;
    --t.to;
    Plan plan{t, {}};
    if (manual) {
        const auto& labels = train.route().labels;
        const auto& stations = train.route().stations;
        string label = ask("Seat (e.g. " + labels.front() + ")");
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
    showPlan(train.route(), plan);
    string answer = ask("Book this itinerary? [y/N]");
    if (answer != "y" && answer != "Y") {
        cout << "No booking made.\n";
        return;
    }
    int id = train.book(plan);
    if (id) cout << "Booked ticket #" << id << ".\n";
    else cout << "Booking rejected.\n";
}

} // namespace

int main(int argc, char** argv) {
    const string arg = argc > 1 ? argv[1] : "";
    Route route = defaultRoute();
    Session session{"Local", "ningbo-tickets.ltk", "ningbo-tickets.ltk", Session::Empty};
    if (argc == 2 && arg == "--demo") {
        session = {"Demo", "ningbo-demo.ltk", "ningbo-demo.ltk", Session::Example};
    } else if (argc == 2 && arg == "--demo-fresh") {
        session = {"Rehearsal", "data/demo.txt", "rehearsal.ltk", Session::Fail};
    } else if (argc == 2 && arg == "--demo-resume") {
        session = {"Rehearsal", "rehearsal.ltk", "rehearsal.ltk", Session::Fail};
    } else if (argc == 3 && arg == "--route") {
        std::ifstream file(argv[2]);
        if (!file || !readRoute(file, route)) {
            std::cerr << "Cannot read route. Check train code, seat labels and station list.\n";
            return 1;
        }
        string path = "route-" + route.code + ".ltk";
        session = {"Custom", path, path, Session::Empty};
    } else if (argc != 1) {
        std::cerr << "Usage: lastticket [--demo | --demo-fresh | --demo-resume | --route FILE]\n";
        return 1;
    }
    Train train(route);
    if (!session.load(train)) {
        std::cerr << "Cannot load " << session.input
                  << (session.missing == Session::Example ? " or data/demo.txt" : "")
                  << ". Check the route and file format. File left untouched.\n";
        return 1;
    }
    cout << session.mode << " session  /  " << session.output << "  /  "
         << train.tickets().size() << " active tickets\n";
    showMap(train);
    for (;;) {
        cout << "\n  1  Seat map        2  Find best route   3  Pick a seat\n"
             << "  4  All tickets     5  Cancel ticket     6  Save & exit\n";
        string key = ask("Choice");
        if (!std::cin) {
            if (session.save(train)) return 0;
            std::cerr << "Save failed.\n";
            return 1;
        }
        if (key == "1") showMap(train);
        else if (key == "2" || key == "3") reserve(train, key == "3");
        else if (key == "4") {
            if (train.tickets().empty()) cout << "No active tickets.\n";
            for (const Ticket& ticket : train.tickets()) {
                cout << "Ticket #" << ticket.id << '\n';
                showPlan(train.route(), ticket.plan);
            }
        } else if (key == "5") {
            int id;
            std::istringstream input(ask("Ticket number to cancel"));
            string extra;
            if (readNumber(input, id) && !(input >> extra) && train.cancel(id))
                cout << "Cancelled ticket #" << id << ".\n";
            else cout << "Invalid or unknown ticket. No changes made.\n";
        } else if (key == "6") {
            if (session.save(train)) {
                cout << "Saved to " << session.output << ".\n";
                return 0;
            }
            std::cerr << "Save failed. Check disk space and permissions, then retry.\n";
        } else cout << "Choose a number from 1 to 6.\n";
    }
}
