// SPDX-License-Identifier: MIT
// Basic data types of the Highway Perception Viewer.
//
// Coordinate frames (see docs/architecture.md, section 4):
//  * World frame W: x along the road [m], y to the left [m],
//                   origin at the right road edge at simulation start.
//  * Ego frame   E: origin at the vehicle center, x forward, y to the left
//                   (based on ISO 8855).
//  * Sensor frame S: origin at the mounting position, x along the sensor axis.
#pragma once

#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace hwp {

constexpr double kPi = 3.14159265358979323846;
constexpr double deg2rad(double deg) {
    return deg * kPi / 180.0;
}
constexpr double rad2deg(double rad) {
    return rad * 180.0 / kPi;
}

/// 2D vector / point in meters.
struct Vec2 {
    double x{0.0};
    double y{0.0};

    Vec2 operator+(const Vec2& o) const { return {x + o.x, y + o.y}; }
    Vec2 operator-(const Vec2& o) const { return {x - o.x, y - o.y}; }
    Vec2 operator*(double s) const { return {x * s, y * s}; }
    double dot(const Vec2& o) const { return x * o.x + y * o.y; }
    double norm() const { return std::hypot(x, y); }
};

/// Mounting pose of a sensor relative to the vehicle center (ego frame).
struct MountPose {
    double x{0.0};    ///< [m] forward
    double y{0.0};    ///< [m] to the left
    double yaw{0.0};  ///< [rad] viewing direction, 0 = forward, pi = backward
};

enum class ObjectClass : std::uint8_t { Car, Truck, Motorcycle, Unknown };
enum class LineType : std::uint8_t { Solid, Dashed, Unknown };

std::string toString(ObjectClass c);
std::string toString(LineType t);
/// Case-insensitive; returns Unknown for unrecognized text.
ObjectClass objectClassFromString(const std::string& s);
LineType lineTypeFromString(const std::string& s);

/// Ground-truth state of a vehicle in the world frame.
struct VehicleState {
    int id{0};
    ObjectClass cls{ObjectClass::Car};
    Vec2 pos;  ///< center [m]
    Vec2 vel;  ///< [m/s]
    double length{4.6};
    double width{1.9};
};

/// Lane marking as a line y = const in the world frame.
struct LaneMarking {
    int index{0};  ///< 0 = right road edge, laneCount = left road edge
    double y{0.0};
    LineType type{LineType::Solid};
};

/// Geometry of a straight highway section with any number of lanes.
struct Road {
    int laneCount{3};
    double laneWidth{3.75};
    double dashLength{6.0};  ///< painted dash [m] (German highway: 6 m)
    double gapLength{12.0};  ///< gap between dashes [m] (German highway: 12 m)
    std::vector<LaneMarking> markings;

    /// Creates default markings: road edges solid, lines between lanes dashed.
    void buildDefaultMarkings();
    /// Lateral position of the center of a lane (0 = rightmost lane).
    double laneCenterY(int lane) const { return (lane + 0.5) * laneWidth; }
    /// Lane index for a lateral position; -1 if outside the road.
    int laneAt(double y) const;
    /// Is there paint on marking m at longitudinal world position x?
    bool isPainted(const LaneMarking& m, double xWorld) const;
};

}  // namespace hwp