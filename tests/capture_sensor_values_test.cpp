// Unit tests for CaptureSensorValues.
// Traceability: PR-8; SA Process 1 (calls 1.1-1.4 only for arrived samples).

#include <gtest/gtest.h>

extern "C" {
#include "capture_sensor_values.h"
#include "sensor_store.h"
}

namespace {

class CaptureSensorValuesTest : public ::testing::Test {
protected:
    void SetUp() override { SensorStore_Init(); }

    // Put a known non-default value in every stored field.
    static void PresetAllTrue() {
        UpdateFrontSensor(true);
        UpdateLeftSensor(true);
        UpdateRightSensor(true);
        UpdateDustSensor(true);
    }
};

void ExpectValues(bool f, bool l, bool r, bool d) {
    const SensorValues v = ReadLatestSensorValues();
    EXPECT_EQ(v.front_obstacle, f);
    EXPECT_EQ(v.left_obstacle, l);
    EXPECT_EQ(v.right_obstacle, r);
    EXPECT_EQ(v.dust_detected, d);
}

// TC-CSV-01: no sample arrived -> no update module is called, store unchanged.
TEST_F(CaptureSensorValuesTest, NoArrivalLeavesStoreUnchanged) {
    PresetAllTrue();
    const SensorSamples s = {};  // all arrival flags false, values false
    CaptureSensorValues(&s);
    ExpectValues(true, true, true, true);
}

// TC-CSV-02: front interrupt sample only -> only front changes.
TEST_F(CaptureSensorValuesTest, FrontArrivalUpdatesOnlyFront) {
    SensorSamples s = {};
    s.front_arrived = true;
    s.front_sensor_input = true;
    s.left_sensor_input = true;   // not arrived: must be ignored
    s.right_sensor_input = true;  // not arrived: must be ignored
    s.dust_sensor_input = true;   // not arrived: must be ignored
    CaptureSensorValues(&s);
    ExpectValues(true, false, false, false);
}

// TC-CSV-03: left periodic sample only -> only left changes.
TEST_F(CaptureSensorValuesTest, LeftArrivalUpdatesOnlyLeft) {
    SensorSamples s = {};
    s.left_arrived = true;
    s.left_sensor_input = true;
    s.front_sensor_input = true;
    CaptureSensorValues(&s);
    ExpectValues(false, true, false, false);
}

// TC-CSV-04: right periodic sample only -> only right changes.
TEST_F(CaptureSensorValuesTest, RightArrivalUpdatesOnlyRight) {
    SensorSamples s = {};
    s.right_arrived = true;
    s.right_sensor_input = true;
    s.dust_sensor_input = true;
    CaptureSensorValues(&s);
    ExpectValues(false, false, true, false);
}

// TC-CSV-05: dust periodic sample only -> only dust changes.
TEST_F(CaptureSensorValuesTest, DustArrivalUpdatesOnlyDust) {
    SensorSamples s = {};
    s.dust_arrived = true;
    s.dust_sensor_input = true;
    s.left_sensor_input = true;
    CaptureSensorValues(&s);
    ExpectValues(false, false, false, true);
}

// TC-CSV-06: all samples arrive together -> all four values replaced.
TEST_F(CaptureSensorValuesTest, AllArrivalsUpdateAll) {
    const SensorSamples s = {true, true, true, true, true, true, true, true};
    CaptureSensorValues(&s);
    ExpectValues(true, true, true, true);
}

// TC-CSV-07: an arrived false sample replaces a stored true (latest value wins).
TEST_F(CaptureSensorValuesTest, ArrivedFalseSamplesReplaceTrue) {
    PresetAllTrue();
    const SensorSamples s = {true, false, true, false, true, false, true, false};
    CaptureSensorValues(&s);
    ExpectValues(false, false, false, false);
}

// TC-CSV-08: NULL pointer is rejected without touching the store (c-coding rule).
TEST_F(CaptureSensorValuesTest, NullPointerIsIgnored) {
    PresetAllTrue();
    CaptureSensorValues(nullptr);
    ExpectValues(true, true, true, true);
}

}  // namespace
