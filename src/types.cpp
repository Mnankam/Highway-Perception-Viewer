// SPDX-License-Identifier: MIT
#include "hwp/types.hpp"

#include <algorithm>
#include <cctype>

namespace hwp {

namespace {

std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

}  // namespace

std::string toString(ObjectClass c) {
    switch (c) {
        case ObjectClass::Car: return "car";
        case ObjectClass::Truck: return "truck";
        case ObjectClass::Motorcycle: return "motorcycle";
        case ObjectClass::Unknown: break;
    }
    return "unknown";
}

std::string toString(LineType t) {
    switch (t) {
        case LineType::Solid: return "solid";
        case LineType::Dashed: return "dashed";
        case LineType::Unknown: break;
    }
    return "unknown";
}

ObjectClass objectClassFromString(const std::string& s) {
    const auto l = toLower(s);
    if (l == "car") return ObjectClass::Car;
    if (l == "truck") return ObjectClass::Truck;
    if (l == "motorcycle") return ObjectClass::Motorcycle;
    return ObjectClass::Unknown;
}

LineType lineTypeFromString(const std::string& s) {
    const auto l = toLower(s);
    if (l == "solid") return LineType::Solid;
    if (l == "dashed") return LineType::Dashed;
    return LineType::Unknown;
}

void Road::buildDefaultMarkings() {
    markings.clear();
    for (int i = 0; i <= laneCount; ++i) {
        const bool roadEdge = (i == 0 || i == laneCount);
        markings.push_back({i, i * laneWidth, roadEdge ? LineType::Solid : LineType::Dashed});
    }
}

int Road::laneAt(double y) const {
    if (y < 0.0 || y >= laneCount * laneWidth) return -1;
    return static_cast<int>(std::floor(y / laneWidth));
}

bool Road::isPainted(const LaneMarking& m, double xWorld) const {
    if (m.type != LineType::Dashed) return true;
    const double period = dashLength + gapLength;
    double phase = std::fmod(xWorld, period);
    if (phase < 0.0) phase += period;  // fmod keeps the sign of xWorld
    return phase < dashLength;
}

}  // namespace hwp