// Unit tests for CommandDirection.
// Traceability: PR-6, PR-13; SA Process 3.1.

#include <gtest/gtest.h>

extern "C" {
#include "command_direction.h"
}

namespace {

class CommandDirectionTest : public ::testing::TestWithParam<Direction> {};

// TC-CD-01..05: every Direction Command value is sent to the motor unchanged.
TEST_P(CommandDirectionTest, SendsDirectionUnchanged) {
    CommandDirection(GetParam());
    EXPECT_EQ(CommandDirection_LastSent(), GetParam());
}

INSTANTIATE_TEST_SUITE_P(AllDirections, CommandDirectionTest,
                         ::testing::Values(DIRECTION_FORWARD, DIRECTION_BACKWARD,
                                           DIRECTION_TURN_LEFT, DIRECTION_TURN_RIGHT,
                                           DIRECTION_STOP));

// TC-CD-06: a later command replaces the earlier one.
TEST(CommandDirectionSequenceTest, LatestCommandIsSent) {
    CommandDirection(DIRECTION_TURN_LEFT);
    CommandDirection(DIRECTION_STOP);
    EXPECT_EQ(CommandDirection_LastSent(), DIRECTION_STOP);
}

}  // namespace
