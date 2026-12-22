#pragma once

#include "train.hpp"

namespace rail {

bool readRoute(std::istream& in, Route& route);

// Input and output differ for a fresh rehearsal. Only the rehearsal file is written.
struct Session {
    std::string mode, input, output;
    enum MissingFile { Fail, Empty, Example } missing;
    bool load(Train& train) const;
    bool save(const Train& train) const;
};

} // namespace rail
