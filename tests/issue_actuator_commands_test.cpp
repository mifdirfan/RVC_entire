// Unit tests for IssueActuatorCommands with the real actuator modules.
// Traceability: PR-6, PR-12, PR-13; SA Process 3.

#include <gtest/gtest.h>

#include <tuple>

extern "C" {
#include "command_cleaner_mode.h"
#include "command_direction.h"
#include "issue_actuator_commands.h"
}

namespace {

class IssueActuatorCommandsTest
    : public ::testing::TestWithParam<std::tuple<Direction, Clean>> {};

// TC-IAC-01..15: every Direction x Clean pair reaches motor and cleaner unchanged.
TEST_P(IssueActuatorCommandsTest, DeliversBothCommandsUnchanged) {
    const Direction dir = std::get<0>(GetParam());
    const Clean clean = std::get<1>(GetParam());
    IssueActuatorCommands(dir, clean);
    EXPECT_EQ(CommandDirection_LastSent(), dir);
    EXPECT_EQ(CommandCleanerMode_LastSent(), clean);
}

INSTANTIATE_TEST_SUITE_P(
    AllPairs, IssueActuatorCommandsTest,
    ::testing::Combine(::testing::Values(DIRECTION_FORWARD, DIRECTION_BACKWARD,
                                         DIRECTION_TURN_LEFT, DIRECTION_TURN_RIGHT,
                                         DIRECTION_STOP),
                       ::testing::Values(CLEAN_OFF, CLEAN_ON, CLEAN_UP)));

}  // namespace
