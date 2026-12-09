// SPDX-License-Identifier: MIT
#include "hwp/scenario.hpp"

#include <cmath>
#include <fstream>
#include <map>
#include <set>
#include <sstream>

namespace hwp {

namespace {

constexpr double kKmhToMs = 1.0 / 3.6;

std::string trim(const std::string& s) {
    const auto begin = s.find_first_not_of(" \t\r\n");
    if (begin == std::string::npos) return {};
    const auto end = s.find_last_not_of(" \t\r\n");
    return s.substr(begin, end - begin + 1);
}

std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> parts;
    std::stringstream ss(s);
    std::string item;
    while (std::getline(ss, item, sep)) parts.push_back(trim(item));
    return parts;
}

std::string lineInfo(int line) {
    return "line " + std::to_string(line) + ": ";
}

/// Converts text to a number; the whole text must be a number ("12abc" is rejected).
double toNumber(const std::string& text, const std::string& key, int line) {
    try {
        std::size_t pos = 0;
        const double value = std::stod(text, &pos);
        if (pos == text.size()) return value;
    } catch (const std::exception&) {
        // fall through to the error below
    }
    throw ScenarioError(lineInfo(line) + "'" + key + "' expects a number, got '" + text + "'");
}

/// One [section] of the file with its key/value pairs and line numbers.
struct Section {
    std::string name;
    int line{0};
    std::map<std::string, std::pair<std::string, int>> values;  // key -> (value, line)
};

/// Reads keys from a section and remembers which keys were used,
/// so that typos in the scenario file are reported as errors.
class SectionReader {
public:
    explicit SectionReader(const Section& s) : section_(s) {}

    bool has(const std::string& key) const { return section_.values.count(key) != 0; }

    std::string text(const std::string& key, const std::string& fallback) {
        used_.insert(key);
        const auto it = section_.values.find(key);
        return it == section_.values.end() ? fallback : it->second.first;
    }

    double number(const std::string& key, double fallback) {
        used_.insert(key);
        const auto it = section_.values.find(key);
        if (it == section_.values.end()) return fallback;
        return toNumber(it->second.first, key, it->second.second);
    }

    int integer(const std::string& key, int fallback) {
        const double value = number(key, fallback);
        if (std::floor(value) != value) {
            throw ScenarioError(lineInfo(lineOf(key)) + "'" + key + "' must be an integer");
        }
        return static_cast<int>(value);
    }

    std::vector<double> numberList(const std::string& key) {
        used_.insert(key);
        std::vector<double> result;
        const auto it = section_.values.find(key);
        if (it == section_.values.end() || it->second.first.empty()) return result;
        for (const auto& part : split(it->second.first, ',')) {
            result.push_back(toNumber(part, key, it->second.second));
        }
        return result;
    }

    int lineOf(const std::string& key) const {
        const auto it = section_.values.find(key);
        return it == section_.values.end() ? section_.line : it->second.second;
    }

    /// Throws if the section contains a key that was never read (typo).
    void rejectUnknownKeys() const {
        for (const auto& [key, value] : section_.values) {
            if (used_.count(key) == 0) {
                throw ScenarioError(lineInfo(value.second) + "unknown key '" + key + "' in [" + section_.name + "]");
            }
        }
    }

private:
    const Section& section_;
    std::set<std::string> used_;
};

/// Splits the file into sections. Comments start with '#' or ';'.
std::vector<Section> readSections(std::istream& in) {
    std::vector<Section> sections;
    std::string raw;
    int lineNo = 0;
    while (std::getline(in, raw)) {
        ++lineNo;
        std::string line = raw;
        if (const auto comment = line.find_first_of("#;"); comment != std::string::npos) {
            line = line.substr(0, comment);
        }
        line = trim(line);
        if (line.empty()) continue;

        if (line.front() == '[') {
            if (line.back() != ']') throw ScenarioError(lineInfo(lineNo) + "missing ']'");
            sections.push_back({trim(line.substr(1, line.size() - 2)), lineNo, {}});
            continue;
        }
        const auto eq = line.find('=');
        if (eq == std::string::npos) throw ScenarioError(lineInfo(lineNo) + "expected 'key = value'");
        if (sections.empty()) throw ScenarioError(lineInfo(lineNo) + "key outside of a [section]");
        sections.back().values[trim(line.substr(0, eq))] = {trim(line.substr(eq + 1)), lineNo};
    }
    return sections;
}

void applyClassDefaults(VehicleSpec& v) {
    switch (v.cls) {
        case ObjectClass::Truck:
            v.length = 16.5;
            v.width = 2.55;
            break;
        case ObjectClass::Motorcycle:
            v.length = 2.2;
            v.width = 0.8;
            break;
        case ObjectClass::Car:
        case ObjectClass::Unknown:
            v.length = 4.6;
            v.width = 1.9;
            break;
    }
}

MountPose readMount(SectionReader& r, const MountPose& fallback) {
    return {r.number("x", fallback.x), r.number("y", fallback.y), deg2rad(r.number("yaw_deg", rad2deg(fallback.yaw)))};
}

RadarConfig readRadar(SectionReader& r, std::size_t index) {
    RadarConfig c;
    c.name = r.text("name", "radar_" + std::to_string(index));
    c.mount = readMount(r, c.mount);
    c.maxRange = r.number("range", c.maxRange);
    c.fov = deg2rad(r.number("fov_deg", rad2deg(c.fov)));
    c.nearRange = r.number("near_range", c.nearRange);
    c.nearFov = deg2rad(r.number("near_fov_deg", rad2deg(c.nearFov)));
    c.sigmaRange = r.number("sigma_range", c.sigmaRange);
    c.sigmaAzimuth = deg2rad(r.number("sigma_azimuth_deg", rad2deg(c.sigmaAzimuth)));
    c.sigmaRangeRate = r.number("sigma_range_rate", c.sigmaRangeRate);
    c.clutterRate = r.number("clutter_rate", c.clutterRate);
    c.pdNear = r.number("pd_near", c.pdNear);
    c.pdFar = r.number("pd_far", c.pdFar);
    c.multipathProb = r.number("multipath_prob", c.multipathProb);
    return c;
}

CameraConfig readCamera(SectionReader& r, std::size_t index) {
    CameraConfig c;
    c.name = r.text("name", "camera_" + std::to_string(index));
    c.mount = readMount(r, c.mount);
    c.maxRange = r.number("range", c.maxRange);
    c.fov = deg2rad(r.number("fov_deg", rad2deg(c.fov)));
    c.laneRange = r.number("lane_range", c.laneRange);
    c.sigmaLongRel = r.number("sigma_long_rel", c.sigmaLongRel);
    c.sigmaLat = r.number("sigma_lat", c.sigmaLat);
    c.misclassProb = r.number("misclass_prob", c.misclassProb);
    c.lineSampleDropout = r.number("line_dropout", c.lineSampleDropout);
    c.dashedThreshold = r.number("dashed_threshold", c.dashedThreshold);
    return c;
}

/// Default sensor set if the file defines none: front radar, rear radar, front camera.
void addDefaultSensors(Scenario& sc) {
    if (sc.radars.empty()) {
        RadarConfig front;
        RadarConfig rear;
        rear.name = "radar_rear";
        rear.mount = {-2.3, 0.0, kPi};
        rear.maxRange = 80.0;
        rear.fov = deg2rad(150.0);
        rear.nearRange = 0.0;
        rear.nearFov = 0.0;
        rear.pdFar = 0.85;
        rear.clutterRate = 0.2;
        sc.radars = {front, rear};
    }
    if (sc.cameras.empty()) sc.cameras = {CameraConfig{}};
}

}  // namespace

Scenario parseScenario(std::istream& in) {
    Scenario sc;
    std::vector<std::string> markingTypes;

    for (const auto& section : readSections(in)) {
        SectionReader r(section);
        if (section.name == "scenario") {
            sc.name = r.text("name", sc.name);
            sc.description = r.text("description", "");
            sc.duration = r.number("duration", sc.duration);
            sc.dt = r.number("dt", sc.dt);
            sc.seed = static_cast<unsigned>(r.integer("seed", static_cast<int>(sc.seed)));
            sc.snapshotTimes = r.numberList("snapshots");
        } else if (section.name == "road") {
            sc.road.laneCount = r.integer("lanes", sc.road.laneCount);
            sc.road.laneWidth = r.number("lane_width", sc.road.laneWidth);
            sc.road.dashLength = r.number("dash_length", sc.road.dashLength);
            sc.road.gapLength = r.number("gap_length", sc.road.gapLength);
            const auto m = r.text("markings", "");
            if (!m.empty()) markingTypes = split(m, ',');
        } else if (section.name == "ego") {
            sc.egoLane = r.integer("lane", sc.egoLane);
            sc.egoSpeed = r.number("speed_kmh", sc.egoSpeed / kKmhToMs) * kKmhToMs;
        } else if (section.name == "vehicle") {
            VehicleSpec v;
            v.id = r.integer("id", static_cast<int>(sc.vehicles.size()) + 1);
            const auto clsText = r.text("class", "car");
            v.cls = objectClassFromString(clsText);
            if (v.cls == ObjectClass::Unknown) {
                throw ScenarioError(lineInfo(r.lineOf("class")) + "unknown vehicle class '" + clsText + "'");
            }
            applyClassDefaults(v);
            v.lane = r.integer("lane", 0);
            v.s0 = r.number("s0", 0.0);
            v.speed = r.number("speed_kmh", 100.0) * kKmhToMs;
            v.length = r.number("length", v.length);
            v.width = r.number("width", v.width);
            if (r.has("lane_change_at")) {
                LaneChange lc;
                lc.tStart = r.number("lane_change_at", 0.0);
                lc.duration = r.number("lane_change_duration", lc.duration);
                lc.targetLane = r.integer("target_lane", v.lane);
                v.laneChange = lc;
            }
            sc.vehicles.push_back(v);
        } else if (section.name == "radar") {
            sc.radars.push_back(readRadar(r, sc.radars.size()));
        } else if (section.name == "camera") {
            sc.cameras.push_back(readCamera(r, sc.cameras.size()));
        } else {
            throw ScenarioError(lineInfo(section.line) + "unknown section [" + section.name + "]");
        }
        r.rejectUnknownKeys();
    }

    // Markings are built after all sections are read, because lanes may change.
    sc.road.buildDefaultMarkings();
    if (!markingTypes.empty()) {
        const auto expected = static_cast<std::size_t>(sc.road.laneCount) + 1;
        if (markingTypes.size() != expected) {
            throw ScenarioError("road.markings: expected " + std::to_string(expected) + " entries (lanes + 1), got " +
                                std::to_string(markingTypes.size()));
        }
        for (std::size_t i = 0; i < markingTypes.size(); ++i) {
            const auto type = lineTypeFromString(markingTypes[i]);
            if (type == LineType::Unknown) {
                throw ScenarioError("road.markings: unknown line type '" + markingTypes[i] + "'");
            }
            sc.road.markings[i].type = type;
        }
    }
    addDefaultSensors(sc);
    validate(sc);
    return sc;
}

Scenario loadScenario(const std::string& path) {
    std::ifstream file(path);
    if (!file) throw ScenarioError("cannot open scenario file: " + path);
    return parseScenario(file);
}

Scenario defaultScenario() {
    std::istringstream in(R"(
[scenario]
name = default
description = 3 lanes, truck on the right, overtaking car cuts in ahead of the ego vehicle
duration = 20
snapshots = 3, 9, 15

[road]
lanes = 3

[ego]
lane = 1
speed_kmh = 120

[vehicle]
id = 1
class = truck
lane = 0
s0 = 35
speed_kmh = 85

[vehicle]
id = 2
lane = 1
s0 = 70
speed_kmh = 115

[vehicle]
id = 3
lane = 2
s0 = -40
speed_kmh = 150
lane_change_at = 6
lane_change_duration = 4
target_lane = 1

[vehicle]
id = 4
lane = 2
s0 = 120
speed_kmh = 140
)");
    return parseScenario(in);
}

void validate(const Scenario& sc) {
    if (sc.dt <= 0.0 || sc.dt > 1.0) throw ScenarioError("dt must be in (0, 1] s");
    if (sc.duration <= 0.0) throw ScenarioError("duration must be > 0");
    if (sc.road.laneCount < 1 || sc.road.laneCount > 6) throw ScenarioError("lanes must be in [1, 6]");
    if (sc.road.laneWidth < 2.0) throw ScenarioError("lane_width must be >= 2 m");

    auto laneValid = [&](int lane) { return lane >= 0 && lane < sc.road.laneCount; };
    if (!laneValid(sc.egoLane)) throw ScenarioError("ego.lane is outside the road");

    std::set<int> ids;
    for (const auto& v : sc.vehicles) {
        const std::string who = "vehicle " + std::to_string(v.id) + ": ";
        if (v.id <= 0) throw ScenarioError(who + "id must be > 0 (0 is the ego vehicle)");
        if (!ids.insert(v.id).second) throw ScenarioError(who + "duplicate id");
        if (!laneValid(v.lane)) throw ScenarioError(who + "lane is outside the road");
        if (v.laneChange) {
            if (!laneValid(v.laneChange->targetLane)) throw ScenarioError(who + "target_lane is outside the road");
            if (v.laneChange->duration <= 0.0) throw ScenarioError(who + "lane_change_duration must be > 0");
        }
    }
    for (const auto& r : sc.radars) {
        if (r.maxRange <= 0.0 || r.fov <= 0.0) throw ScenarioError("radar " + r.name + ": range and fov must be > 0");
    }
    for (const auto& c : sc.cameras) {
        if (c.maxRange <= 0.0 || c.fov <= 0.0) throw ScenarioError("camera " + c.name + ": range and fov must be > 0");
    }
}

}  // namespace hwp