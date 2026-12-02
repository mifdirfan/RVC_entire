// Unit tests for GenerateTick.
// Traceability: PR-10 (internal tick); SA Process 2.1.

#include <gtest/gtest.h>

extern "C" {
#include "generate_tick.h"
}

namespace {

class GenerateTickTest : public ::testing::Test {
protected:
    void SetUp() override { GenerateTick_Init(); }
};

// TC-GT-01: no tick has occurred after initialisation.
TEST_F(GenerateTickTest, CountStartsAtZero) {
    EXPECT_EQ(GenerateTick_Count(), 0u);
}

// TC-GT-02: each call produces exactly one Tick.
TEST_F(GenerateTickTest, EachCallProducesOneTick) {
    GenerateTick();
    EXPECT_EQ(GenerateTick_Count(), 1u);
    GenerateTick();
    GenerateTick();
    EXPECT_EQ(GenerateTick_Count(), 3u);
}

// TC-GT-03: Init restarts the count.
TEST_F(GenerateTickTest, InitRestartsCount) {
    GenerateTick();
    GenerateTick();
    GenerateTick_Init();
    EXPECT_EQ(GenerateTick_Count(), 0u);
}

}  // namespace
