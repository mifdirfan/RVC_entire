// Unit tests for the sensor store modules.
// Traceability: PR-8; SA Processes 1.1, 1.2, 1.3, 1.4, 2.2.1; D1 Latest Sensor Values.

#include <gtest/gtest.h>

extern "C" {
#include "sensor_store.h"
}

namespace {

class SensorStoreTest : public ::testing::Test {
protected:
    void SetUp() override { SensorStore_Init(); }
};

void ExpectValues(const SensorValues &v, bool f, bool l, bool r, bool d) {
    EXPECT_EQ(v.front_obstacle, f);
    EXPECT_EQ(v.left_obstacle, l);
    EXPECT_EQ(v.right_obstacle, r);
    EXPECT_EQ(v.dust_detected, d);
}

// TC-SS-01: D1 starts with every value false until the first sample (DD section 3, FSM interp. 2).
TEST_F(SensorStoreTest, InitialValuesAreAllFalse) {
    ExpectValues(ReadLatestSensorValues(), false, false, false, false);
}

// TC-SS-02: Process 1.1 stores the front sample and touches nothing else.
TEST_F(SensorStoreTest, UpdateFrontChangesOnlyFront) {
    UpdateFrontSensor(true);
    ExpectValues(ReadLatestSensorValues(), true, false, false, false);
}

// TC-SS-03: Process 1.2 stores the left sample and touches nothing else.
TEST_F(SensorStoreTest, UpdateLeftChangesOnlyLeft) {
    UpdateLeftSensor(true);
    ExpectValues(ReadLatestSensorValues(), false, true, false, false);
}

// TC-SS-04: Process 1.3 stores the right sample and touches nothing else.
TEST_F(SensorStoreTest, UpdateRightChangesOnlyRight) {
    UpdateRightSensor(true);
    ExpectValues(ReadLatestSensorValues(), false, false, true, false);
}

// TC-SS-05: Process 1.4 stores the dust sample and touches nothing else.
TEST_F(SensorStoreTest, UpdateDustChangesOnlyDust) {
    UpdateDustSensor(true);
    ExpectValues(ReadLatestSensorValues(), false, false, false, true);
}

// TC-SS-06: PR-8 "the controller uses the latest value": a new sample replaces the old one.
TEST_F(SensorStoreTest, LatestSampleReplacesPrevious) {
    UpdateFrontSensor(true);
    UpdateLeftSensor(true);
    UpdateRightSensor(true);
    UpdateDustSensor(true);
    ExpectValues(ReadLatestSensorValues(), true, true, true, true);

    UpdateFrontSensor(false);
    UpdateLeftSensor(false);
    UpdateRightSensor(false);
    UpdateDustSensor(false);
    ExpectValues(ReadLatestSensorValues(), false, false, false, false);
}

// TC-SS-07: Process 2.2.1 reads without changing the store.
TEST_F(SensorStoreTest, ReadDoesNotModifyStore) {
    UpdateLeftSensor(true);
    UpdateDustSensor(true);
    ExpectValues(ReadLatestSensorValues(), false, true, false, true);
    ExpectValues(ReadLatestSensorValues(), false, true, false, true);
}

// TC-SS-08: Init returns a used store to the all-false state.
TEST_F(SensorStoreTest, InitResetsStore) {
    UpdateFrontSensor(true);
    UpdateDustSensor(true);
    SensorStore_Init();
    ExpectValues(ReadLatestSensorValues(), false, false, false, false);
}

}  // namespace
