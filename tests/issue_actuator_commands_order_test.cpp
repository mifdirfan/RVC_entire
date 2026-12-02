// Call-structure test for IssueActuatorCommands using link-time fakes.
// Traceability: Structure Chart section 3 step 7 and section 5:
// IssueActuatorCommands calls CommandDirection once, then CommandCleanerMode once.
//
// This executable defines CommandDirection and CommandCleanerMode itself, so the
// real actuator objects are not pulled from the rvc_core archive.

#include <gtest/gtest.h>

#include <string>
#include <vector>

extern "C" {
#include "issue_actuator_commands.h"
}

namespace {
std::vector<std::string> g_calls;
Direction g_direction_arg;
Clean g_clean_arg;
}  // namespace

extern "C" void CommandDirection(Direction direction_command) {
    g_calls.push_back("CommandDirection");
    g_direction_arg = direction_command;
}

extern "C" void CommandCleanerMode(Clean clean_command) {
    g_calls.push_back("CommandCleanerMode");
    g_clean_arg = clean_command;
}

namespace {

// TC-IAC-16: exactly one call to each actuator module, CommandDirection first,
// each receiving its own command unchanged.
TEST(IssueActuatorCommandsOrderTest, CallsDirectionThenCleanerOnce) {
    g_calls.clear();
    IssueActuatorCommands(DIRECTION_TURN_RIGHT, CLEAN_OFF);
    const std::vector<std::string> expected = {"CommandDirection", "CommandCleanerMode"};
    EXPECT_EQ(g_calls, expected);
    EXPECT_EQ(g_direction_arg, DIRECTION_TURN_RIGHT);
    EXPECT_EQ(g_clean_arg, CLEAN_OFF);
}

}  // namespace
