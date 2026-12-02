// Unit tests for CommandCleanerMode.
// Traceability: PR-6, PR-12, PR-13; SA Process 3.2.

#include <gtest/gtest.h>

extern "C" {
#include "command_cleaner_mode.h"
}

namespace {

class CommandCleanerModeTest : public ::testing::TestWithParam<Clean> {};

// TC-CC-01..03: every Clean Command value (PR-12) is sent to the cleaner unchanged.
TEST_P(CommandCleanerModeTest, SendsCleanUnchanged) {
    CommandCleanerMode(GetParam());
    EXPECT_EQ(CommandCleanerMode_LastSent(), GetParam());
}

INSTANTIATE_TEST_SUITE_P(AllCleanModes, CommandCleanerModeTest,
                         ::testing::Values(CLEAN_OFF, CLEAN_ON, CLEAN_UP));

// TC-CC-04: a later command replaces the earlier one.
TEST(CommandCleanerModeSequenceTest, LatestCommandIsSent) {
    CommandCleanerMode(CLEAN_UP);
    CommandCleanerMode(CLEAN_OFF);
    EXPECT_EQ(CommandCleanerMode_LastSent(), CLEAN_OFF);
}

}  // namespace
