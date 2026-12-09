// SPDX-License-Identifier: MIT
// Scenario description and parser for the INI-based scenario files.
#pragma once

#include <istream>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "hwp/types.hpp"

namespace hwp {

/// Lane change of a vehicle (cut-in / cut-out).
struct LaneChange {
    double tStart{0.0};    ///< [s] start time
    double duration{4.0};  ///< [s] time to complete the lane change
    int targetLane{0};
};

/// Description of one traffic vehicle as given in the scenario file.
struct VehicleSpec {
    int id{0};
    ObjectClass cls{ObjectClass::Car};
    int lane{0};
    double s0{0.0};     ///< [m] start position relative to the ego vehicle
    double speed{0.0};  ///< [m/s]
    double length{4.6};
    double width{1.9};
    std::optional<LaneChange> laneChange;  ///< empty = stays in its lane
};

/// Parameters of a radar sensor.
struct RadarConfig {
    std::string name{"radar_front"};
    MountPose mount{3.7, 0.0, 0.0};
    double maxRange{200.0};             ///< [m] long-range beam
    double fov{deg2rad(20.0)};          ///< [rad] full opening angle, long range
    double nearRange{70.0};             ///< [m] short-range beam
    double nearFov{deg2rad(90.0)};      ///< [rad] full opening angle, short range
    double sigmaRange{0.15};            ///< [m]
    double sigmaAzimuth{deg2rad(0.3)};  ///< [rad]
    double sigmaRangeRate{0.1};         ///< [m/s]
    double clutterRate{0.4};            ///< mean number of false alarms per cycle
    double pdNear{0.98};                ///< detection probability at short range
    double pdFar{0.70};                 ///< detection probability at max. range
    double multipathProb{0.3};          ///< detection probability when occluded
};

/// Parameters of a camera sensor.
struct CameraConfig {
    std::string name{"camera_front"};
    MountPose mount{1.5, 0.0, 0.0};
    double maxRange{120.0};          ///< [m] object detection range
    double fov{deg2rad(60.0)};       ///< [rad] full opening angle
    double laneRange{80.0};          ///< [m] lane line detection range
    double sigmaLongRel{0.03};       ///< longitudinal error relative to distance
    double sigmaLat{0.15};           ///< [m] lateral error
    double misclassProb{0.03};       ///< probability of a wrong object class
    double lineSampleDropout{0.05};  ///< probability that paint is not seen
    double dashedThreshold{0.75};    ///< paint ratio below threshold => dashed
    double minVisibleFraction{0.3};  ///< minimum visible part of an object
};

/// Complete scenario: road, ego vehicle, traffic and sensors.
struct Scenario {
    std::string name{"default"};
    std::string description;
    double duration{20.0};  ///< [s]
    double dt{0.05};        ///< [s] cycle time (20 Hz)
    unsigned seed{42};      ///< random seed (reproducibility, NF-REP-01)
    Road road;
    int egoLane{1};
    double egoSpeed{33.3};  ///< [m/s]
    std::vector<VehicleSpec> vehicles;
    std::vector<RadarConfig> radars;
    std::vector<CameraConfig> cameras;
    std::vector<double> snapshotTimes;  ///< [s] times for static images
};

/// Thrown for invalid scenario files (REQ-F-SC-05).
class ScenarioError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/// Parses a scenario in INI format (see scenarios/*.ini).
Scenario parseScenario(std::istream& in);
/// Loads and parses a scenario file.
Scenario loadScenario(const std::string& path);
/// Built-in default scenario (REQ-F-SC-06).
Scenario defaultScenario();
/// Checks plausibility; throws ScenarioError on invalid values.
void validate(const Scenario& sc);

}  // namespace hwp