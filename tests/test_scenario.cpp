// SPDX-License-Identifier: MIT
// Unit tests for the scenario parser (REQ-F-SC-01 ... REQ-F-SC-06).
#include <gtest/gtest.h>

#include <sstream>
#include <string>

#include "hwp/scenario.hpp"

using namespace hwp;

namespace {

/// Parses a scenario given as text (no file needed).
Scenario parse(const std::string& text) {
    std::istringstream in(text);
    return parseScenario(in);
}

/// Returns the error message of an invalid scenario, or "" if it is valid.
std::string errorOf(const std::string& text) {
    try {
        parse(text);
    } catch (const ScenarioError& e) {
        return e.what();
    }
    return "";
}

}  // namespace

// ---------------------------------------------------------------------------
// Valid input
// ---------------------------------------------------------------------------

TEST(Scenario, DefaultScenarioIsValid) {  // REQ-F-SC-06
    const auto sc = defaultScenario();
    EXPECT_EQ(sc.road.laneCount, 3);
    EXPECT_EQ(sc.vehicles.size(), 4u);
    EXPECT_NO_THROW(validate(sc));
}

TEST(Scenario, EmptyFileUsesDefaults) {
    const auto sc = parse("");
    EXPECT_EQ(sc.road.laneCount, 3);
    EXPECT_TRUE(sc.vehicles.empty());
    EXPECT_EQ(sc.radars.size(), 2u);  // default sensors: front + rear radar
    EXPECT_EQ(sc.cameras.size(), 1u);
}

TEST(Scenario, ConvertsKmhToMetersPerSecond) {
    const auto sc = parse("[ego]\nspeed_kmh = 108\n[vehicle]\nid = 1\nspeed_kmh = 36\n");
    EXPECT_NEAR(sc.egoSpeed, 30.0, 1e-9);
    EXPECT_NEAR(sc.vehicles[0].speed, 10.0, 1e-9);
}

TEST(Scenario, ConvertsDegreesToRadians) {
    const auto sc = parse("[radar]\nyaw_deg = 180\nfov_deg = 90\n");
    EXPECT_NEAR(sc.radars[0].mount.yaw, kPi, 1e-12);
    EXPECT_NEAR(sc.radars[0].fov, kPi / 2.0, 1e-12);
}

TEST(Scenario, CustomMarkings) {  // REQ-F-SC-02
    const auto sc = parse("[road]\nlanes = 2\nmarkings = solid, solid, solid\n[ego]\nlane = 0\n");
    ASSERT_EQ(sc.road.markings.size(), 3u);
    EXPECT_EQ(sc.road.markings[1].type, LineType::Solid);
}

TEST(Scenario, ClassDefaultDimensions) {  // REQ-F-SC-03
    const auto sc = parse("[vehicle]\nid = 1\nclass = truck\n[vehicle]\nid = 2\nclass = motorcycle\n");
    EXPECT_DOUBLE_EQ(sc.vehicles[0].length, 16.5);
    EXPECT_DOUBLE_EQ(sc.vehicles[1].width, 0.8);
}

TEST(Scenario, ExplicitDimensionsOverrideDefaults) {
    const auto sc = parse("[vehicle]\nid = 1\nclass = truck\nlength = 12\n");
    EXPECT_DOUBLE_EQ(sc.vehicles[0].length, 12.0);
}

TEST(Scenario, LaneChangeIsOptional) {  // REQ-F-SC-04
    const auto sc = parse(
        "[vehicle]\nid = 1\nlane = 2\n"
        "[vehicle]\nid = 2\nlane = 2\nlane_change_at = 5\ntarget_lane = 1\n");
    EXPECT_FALSE(sc.vehicles[0].laneChange.has_value());
    ASSERT_TRUE(sc.vehicles[1].laneChange.has_value());
    EXPECT_DOUBLE_EQ(sc.vehicles[1].laneChange->tStart, 5.0);
    EXPECT_EQ(sc.vehicles[1].laneChange->targetLane, 1);
}

TEST(Scenario, CommentsAndWhitespaceAreIgnored) {
    const auto sc = parse("# comment\n\n  [road]  \n  lanes =   2   ; inline comment\n[ego]\nlane = 0\n");
    EXPECT_EQ(sc.road.laneCount, 2);
}

TEST(Scenario, SnapshotList) {
    const auto sc = parse("[scenario]\nsnapshots = 1.5, 3, 10\n");
    ASSERT_EQ(sc.snapshotTimes.size(), 3u);
    EXPECT_DOUBLE_EQ(sc.snapshotTimes[0], 1.5);
}

TEST(Scenario, ShippedScenarioFileLoads) {  // REQ-F-SC-01
    const auto sc = loadScenario(std::string(HWP_SCENARIO_DIR) + "/highway_cut_in.ini");
    EXPECT_EQ(sc.name, "highway_cut_in");
    EXPECT_EQ(sc.vehicles.size(), 4u);
    EXPECT_EQ(sc.radars.size(), 2u);
}

// ---------------------------------------------------------------------------
// Invalid input must be rejected with a clear message (REQ-F-SC-05)
// ---------------------------------------------------------------------------

TEST(ScenarioErrors, UnknownKeyWithLineNumber) {
    EXPECT_EQ(errorOf("[road]\nlanes = 3\nlanez = 4\n"), "line 3: unknown key 'lanez' in [road]");
}

TEST(ScenarioErrors, UnknownSection) {
    EXPECT_NE(errorOf("[lidar]\nrange = 100\n").find("unknown section [lidar]"), std::string::npos);
}

TEST(ScenarioErrors, NumberWithTrailingText) {
    EXPECT_NE(errorOf("[ego]\nspeed_kmh = 120kmh\n").find("expects a number"), std::string::npos);
}

TEST(ScenarioErrors, FractionalLaneCount) {
    EXPECT_NE(errorOf("[road]\nlanes = 2.5\n").find("must be an integer"), std::string::npos);
}

TEST(ScenarioErrors, UnknownVehicleClass) {
    EXPECT_NE(errorOf("[vehicle]\nid = 1\nclass = bicycle\n").find("unknown vehicle class 'bicycle'"),
              std::string::npos);
}

TEST(ScenarioErrors, WrongNumberOfMarkings) {
    EXPECT_NE(errorOf("[road]\nlanes = 3\nmarkings = solid, dashed\n").find("expected 4 entries"), std::string::npos);
}

TEST(ScenarioErrors, VehicleOutsideRoad) {
    EXPECT_NE(errorOf("[road]\nlanes = 2\n[ego]\nlane = 0\n[vehicle]\nid = 1\nlane = 5\n").find("outside the road"),
              std::string::npos);
}

TEST(ScenarioErrors, DuplicateVehicleId) {
    EXPECT_NE(errorOf("[vehicle]\nid = 1\n[vehicle]\nid = 1\n").find("duplicate id"), std::string::npos);
}

TEST(ScenarioErrors, MissingBracketAndMissingEquals) {
    EXPECT_NE(errorOf("[road\n").find("missing ']'"), std::string::npos);
    EXPECT_NE(errorOf("[road]\nlanes 3\n").find("expected 'key = value'"), std::string::npos);
}

TEST(ScenarioErrors, InvalidTimeStep) {
    EXPECT_NE(errorOf("[scenario]\ndt = 0\n").find("dt must be"), std::string::npos);
}

TEST(ScenarioErrors, MissingFile) {
    EXPECT_THROW(loadScenario("does_not_exist.ini"), ScenarioError);
}