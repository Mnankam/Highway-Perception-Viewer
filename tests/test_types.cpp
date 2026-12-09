// SPDX-License-Identifier: MIT
// Unit tests for the basic data types (REQ-F-SC-02, REQ-F-SC-03).
#include <gtest/gtest.h>

#include "hwp/types.hpp"

using namespace hwp;

// ---------------------------------------------------------------------------
// Vec2 and angle helpers
// ---------------------------------------------------------------------------

TEST(Vec2, Arithmetic) {
    const Vec2 a{3.0, 4.0};
    const Vec2 b{1.0, -2.0};
    EXPECT_DOUBLE_EQ((a + b).x, 4.0);
    EXPECT_DOUBLE_EQ((a - b).y, 6.0);
    EXPECT_DOUBLE_EQ((a * 2.0).x, 6.0);
    EXPECT_DOUBLE_EQ(a.dot(b), -5.0);
    EXPECT_DOUBLE_EQ(a.norm(), 5.0);
}

TEST(Angles, DegreeRadianRoundTrip) {
    EXPECT_DOUBLE_EQ(deg2rad(180.0), kPi);
    EXPECT_DOUBLE_EQ(rad2deg(kPi / 2.0), 90.0);
    EXPECT_NEAR(rad2deg(deg2rad(37.5)), 37.5, 1e-12);
}

// ---------------------------------------------------------------------------
// Enum <-> text conversion
// ---------------------------------------------------------------------------

TEST(Conversion, ObjectClassRoundTrip) {
    for (auto c : {ObjectClass::Car, ObjectClass::Truck, ObjectClass::Motorcycle}) {
        EXPECT_EQ(objectClassFromString(toString(c)), c);
    }
}

TEST(Conversion, IsCaseInsensitive) {
    EXPECT_EQ(objectClassFromString("TRUCK"), ObjectClass::Truck);
    EXPECT_EQ(lineTypeFromString("Dashed"), LineType::Dashed);
}

TEST(Conversion, UnknownTextGivesUnknown) {
    EXPECT_EQ(objectClassFromString("bicycle"), ObjectClass::Unknown);
    EXPECT_EQ(lineTypeFromString(""), LineType::Unknown);
    EXPECT_EQ(toString(LineType::Unknown), "unknown");
}

// ---------------------------------------------------------------------------
// Road geometry
// ---------------------------------------------------------------------------

TEST(Road, DefaultMarkingsSolidEdgesDashedInside) {
    Road r;  // 3 lanes, 3.75 m
    r.buildDefaultMarkings();
    ASSERT_EQ(r.markings.size(), 4u);  // N lanes -> N + 1 lines
    EXPECT_EQ(r.markings[0].type, LineType::Solid);
    EXPECT_EQ(r.markings[1].type, LineType::Dashed);
    EXPECT_EQ(r.markings[2].type, LineType::Dashed);
    EXPECT_EQ(r.markings[3].type, LineType::Solid);
    EXPECT_DOUBLE_EQ(r.markings[3].y, 3 * 3.75);
}

TEST(Road, SingleLaneHasOnlySolidEdges) {
    Road r;
    r.laneCount = 1;
    r.buildDefaultMarkings();
    ASSERT_EQ(r.markings.size(), 2u);
    EXPECT_EQ(r.markings[0].type, LineType::Solid);
    EXPECT_EQ(r.markings[1].type, LineType::Solid);
}

TEST(Road, LaneCenter) {
    Road r;
    EXPECT_DOUBLE_EQ(r.laneCenterY(0), 1.875);
    EXPECT_DOUBLE_EQ(r.laneCenterY(2), 9.375);
}

TEST(Road, LaneAt) {
    Road r;
    EXPECT_EQ(r.laneAt(1.0), 0);
    EXPECT_EQ(r.laneAt(5.0), 1);
    EXPECT_EQ(r.laneAt(3.75), 1);    // exactly on a line -> lane to the left
    EXPECT_EQ(r.laneAt(-0.5), -1);   // right of the road
    EXPECT_EQ(r.laneAt(11.25), -1);  // left road edge is outside
}

TEST(Road, DashedPaintPattern) {
    Road r;
    r.buildDefaultMarkings();
    const auto& dashed = r.markings[1];
    EXPECT_TRUE(r.isPainted(dashed, 0.0));    // start of a dash
    EXPECT_TRUE(r.isPainted(dashed, 5.9));    // still in the 6 m dash
    EXPECT_FALSE(r.isPainted(dashed, 6.0));   // gap starts
    EXPECT_FALSE(r.isPainted(dashed, 17.9));  // end of the 12 m gap
    EXPECT_TRUE(r.isPainted(dashed, 18.0));   // next period
}

TEST(Road, DashedPatternForNegativePositions) {
    Road r;
    r.buildDefaultMarkings();
    const auto& dashed = r.markings[1];
    // -15 m lies 3 m into the period starting at -18 m -> painted
    EXPECT_TRUE(r.isPainted(dashed, -15.0));
    // -10 m lies 8 m into that period -> gap
    EXPECT_FALSE(r.isPainted(dashed, -10.0));
}

TEST(Road, SolidLineIsAlwaysPainted) {
    Road r;
    r.buildDefaultMarkings();
    for (double x : {-100.0, 0.0, 7.0, 1234.5}) EXPECT_TRUE(r.isPainted(r.markings[0], x));
}