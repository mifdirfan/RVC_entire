// Unit tests for the Controller (Level 4 FSM, SA Process 2.2.2).
// Each test names the FSM transition-table rows, requirements (PR-n) and
// recorded FSM interpretations (interp. n) it verifies.
//
// The controller is exercised through its real collaborators: sensor values
// are placed in D1 with the Update*Sensor modules, and the commands are
// observed on the motor/cleaner side of CommandDirection/CommandCleanerMode.

#include <gtest/gtest.h>

#include <cstdint>

extern "C" {
#include "command_cleaner_mode.h"
#include "command_direction.h"
#include "controller.h"
#include "sensor_store.h"
}

namespace {

constexpr ControllerState S_FWD = CONTROLLER_STATE_FORWARD;
constexpr ControllerState S_CUF = CONTROLLER_STATE_CLEAN_UP_FORWARD;
constexpr ControllerState S_CUS = CONTROLLER_STATE_CLEAN_UP_STOPPED;
constexpr ControllerState S_TL = CONTROLLER_STATE_TURN_LEFT;
constexpr ControllerState S_TR = CONTROLLER_STATE_TURN_RIGHT;
constexpr ControllerState S_BW = CONTROLLER_STATE_BACKWARD;
constexpr ControllerState S_CUBP = CONTROLLER_STATE_CLEAN_UP_BACKWARD_PAUSE;

constexpr Direction FWD = DIRECTION_FORWARD;
constexpr Direction BACK = DIRECTION_BACKWARD;
constexpr Direction LEFT = DIRECTION_TURN_LEFT;
constexpr Direction RIGHT = DIRECTION_TURN_RIGHT;
constexpr Direction STOP = DIRECTION_STOP;

constexpr Clean OFF = CLEAN_OFF;
constexpr Clean ON = CLEAN_ON;
constexpr Clean UP = CLEAN_UP;

// Place the latest sensor values in D1.
void Sense(bool front, bool left, bool right, bool dust) {
    UpdateFrontSensor(front);
    UpdateLeftSensor(left);
    UpdateRightSensor(right);
    UpdateDustSensor(dust);
}

void ExpectNow(ControllerState state, Direction dir, Clean clean) {
    EXPECT_EQ(Controller_GetState(), state);
    EXPECT_EQ(CommandDirection_LastSent(), dir);
    EXPECT_EQ(CommandCleanerMode_LastSent(), clean);
}

// Execute one tick and check the resulting state and issued commands.
#define TICK_EXPECT(state, dir, clean)    \
    do {                                  \
        SCOPED_TRACE("tick");             \
        Controller();                     \
        ExpectNow((state), (dir), (clean)); \
    } while (0)

class ControllerTest : public ::testing::Test {
protected:
    void SetUp() override {
        SensorStore_Init();
        // Make sure Init really issues its commands rather than relying on
        // whatever the actuator modules held before.
        CommandDirection(STOP);
        CommandCleanerMode(OFF);
        Controller_Init();
    }

    // Drive the controller into Backward (from Forward, all three blocked).
    void EnterBackward() {
        Sense(true, true, true, false);
        TICK_EXPECT(S_BW, BACK, OFF);
    }

    // Drive the controller into CleanUpForward with cleanup_count = 1.
    void EnterCleanUpForward() {
        Sense(false, false, false, true);
        TICK_EXPECT(S_CUF, FWD, UP);
    }

    // Drive the controller into CleanUpStopped with cleanup_count = 2.
    void EnterCleanUpStopped() {
        EnterCleanUpForward();
        Sense(true, false, false, true);
        TICK_EXPECT(S_CUS, STOP, UP);
    }
};

// ---------------------------------------------------------------------------
// Initial transition
// ---------------------------------------------------------------------------

// TC-C-01: [*] -> Forward / forward, clean_on (interp. 4; PR-2).
TEST_F(ControllerTest, InitStartsForwardWithCleanOn) {
    ExpectNow(S_FWD, FWD, ON);
}

// TC-C-02: Controller_Init mid-turn returns to Forward and clears the turn.
TEST_F(ControllerTest, InitResetsStateAndCounters) {
    Sense(true, false, false, true);
    TICK_EXPECT(S_TL, LEFT, OFF);
    Controller_Init();
    ExpectNow(S_FWD, FWD, ON);
    // A new turn without dust must end in Forward: dust_during_turn was cleared
    // and turn_count restarts at 1.
    Sense(true, false, false, false);
    TICK_EXPECT(S_TL, LEFT, OFF);
    Sense(false, false, false, false);
    TICK_EXPECT(S_TL, LEFT, OFF);
    TICK_EXPECT(S_TL, LEFT, OFF);
    TICK_EXPECT(S_FWD, FWD, ON);
}

// ---------------------------------------------------------------------------
// Forward
// ---------------------------------------------------------------------------

// TC-C-03: Forward -> Forward [not Front and not Dust] (PR-2).
TEST_F(ControllerTest, ForwardStaysForwardWhenClear) {
    Sense(false, false, false, false);
    TICK_EXPECT(S_FWD, FWD, ON);
    TICK_EXPECT(S_FWD, FWD, ON);
}

// TC-C-04: Side obstacles alone do not start a turn (interp. 6).
TEST_F(ControllerTest, ForwardIgnoresSideObstaclesWhenFrontClear) {
    Sense(false, true, true, false);
    TICK_EXPECT(S_FWD, FWD, ON);
}

// TC-C-05: Forward -> TurnLeft [Front and not Left] (PR-3).
TEST_F(ControllerTest, ForwardFrontObstacleTurnsLeft) {
    Sense(true, false, false, false);
    TICK_EXPECT(S_TL, LEFT, OFF);
}

// TC-C-06: Left priority when both turns are possible (PR-9).
TEST_F(ControllerTest, ForwardPrefersLeftWhenBothSidesClear) {
    Sense(true, false, false, false);
    TICK_EXPECT(S_TL, LEFT, OFF);
}

// TC-C-07: Forward -> TurnLeft when the right side is blocked (PR-3).
TEST_F(ControllerTest, ForwardTurnsLeftWhenRightBlocked) {
    Sense(true, false, true, false);
    TICK_EXPECT(S_TL, LEFT, OFF);
}

// TC-C-08: Forward -> TurnRight [Front and Left and not Right] (PR-3).
TEST_F(ControllerTest, ForwardTurnsRightWhenLeftBlocked) {
    Sense(true, true, false, false);
    TICK_EXPECT(S_TR, RIGHT, OFF);
}

// TC-C-09: Forward -> Backward [Front and Left and Right] (PR-4).
TEST_F(ControllerTest, ForwardAllBlockedMovesBackward) {
    Sense(true, true, true, false);
    TICK_EXPECT(S_BW, BACK, OFF);
}

// TC-C-10: Forward -> CleanUpForward [not Front and Dust] (PR-5).
TEST_F(ControllerTest, ForwardDustStartsCleanUp) {
    Sense(false, false, false, true);
    TICK_EXPECT(S_CUF, FWD, UP);
}

// TC-C-11: In Forward a front obstacle is handled before dust (interp. 5).
TEST_F(ControllerTest, ForwardFrontObstacleBeatsDust) {
    Sense(true, false, false, true);
    TICK_EXPECT(S_TL, LEFT, OFF);
}

// ---------------------------------------------------------------------------
// TurnLeft / TurnRight
// ---------------------------------------------------------------------------

// TC-C-12: A left turn lasts 3 ticks, then Forward (PR-3, PR-10; interp. 7).
TEST_F(ControllerTest, LeftTurnLastsThreeTicksThenForward) {
    Sense(true, false, false, false);
    TICK_EXPECT(S_TL, LEFT, OFF);  // turn tick 1
    Sense(false, false, false, false);
    TICK_EXPECT(S_TL, LEFT, OFF);  // turn tick 2
    TICK_EXPECT(S_TL, LEFT, OFF);  // turn tick 3
    TICK_EXPECT(S_FWD, FWD, ON);   // no fourth turn command
}

// TC-C-13: A right turn lasts 3 ticks, then Forward (PR-3, PR-10).
TEST_F(ControllerTest, RightTurnLastsThreeTicksThenForward) {
    Sense(true, true, false, false);
    TICK_EXPECT(S_TR, RIGHT, OFF);
    Sense(false, false, false, false);
    TICK_EXPECT(S_TR, RIGHT, OFF);
    TICK_EXPECT(S_TR, RIGHT, OFF);
    TICK_EXPECT(S_FWD, FWD, ON);
}

// TC-C-14: A front interrupt during a turn does not end it; after the turn the
// controller goes forward and the following Forward tick avoids again (interp. 3, 7).
TEST_F(ControllerTest, TurnIsNotInterruptedByFrontObstacle) {
    Sense(true, false, false, false);
    TICK_EXPECT(S_TL, LEFT, OFF);
    TICK_EXPECT(S_TL, LEFT, OFF);
    TICK_EXPECT(S_TL, LEFT, OFF);
    TICK_EXPECT(S_FWD, FWD, ON);
    TICK_EXPECT(S_TL, LEFT, OFF);
}

// TC-C-15: TurnLeft -> CleanUpForward when dust is seen on a middle turn tick (PR-17).
TEST_F(ControllerTest, DustDuringLeftTurnLeadsToCleanUpForward) {
    Sense(true, false, false, false);
    TICK_EXPECT(S_TL, LEFT, OFF);
    Sense(false, false, false, true);
    TICK_EXPECT(S_TL, LEFT, OFF);  // turn is not interrupted
    Sense(false, false, false, false);
    TICK_EXPECT(S_TL, LEFT, OFF);
    TICK_EXPECT(S_CUF, FWD, UP);   // dust no longer present, still clean_up (interp. 8)
}

// TC-C-16: Dust on the tick that starts the turn counts (interp. 8).
TEST_F(ControllerTest, DustOnTurnStartTickCounts) {
    Sense(true, false, false, true);
    TICK_EXPECT(S_TL, LEFT, OFF);
    Sense(false, false, false, false);
    TICK_EXPECT(S_TL, LEFT, OFF);
    TICK_EXPECT(S_TL, LEFT, OFF);
    TICK_EXPECT(S_CUF, FWD, UP);
}

// TC-C-17: Dust on the tick that completes the turn counts (interp. 8).
TEST_F(ControllerTest, DustOnTurnCompletionTickCounts) {
    Sense(true, false, false, false);
    TICK_EXPECT(S_TL, LEFT, OFF);
    Sense(false, false, false, false);
    TICK_EXPECT(S_TL, LEFT, OFF);
    TICK_EXPECT(S_TL, LEFT, OFF);
    Sense(false, false, false, true);
    TICK_EXPECT(S_CUF, FWD, UP);
}

// TC-C-18: TurnRight -> CleanUpForward when dust is seen during the turn (PR-17).
TEST_F(ControllerTest, DustDuringRightTurnLeadsToCleanUpForward) {
    Sense(true, true, false, false);
    TICK_EXPECT(S_TR, RIGHT, OFF);
    TICK_EXPECT(S_TR, RIGHT, OFF);
    Sense(false, false, false, true);
    TICK_EXPECT(S_TR, RIGHT, OFF);
    Sense(false, false, false, false);
    TICK_EXPECT(S_CUF, FWD, UP);
}

// TC-C-19: dust_during_turn is cleared when the turn state is left.
TEST_F(ControllerTest, DustDuringTurnFlagIsClearedAfterTurn) {
    Sense(true, false, false, true);
    TICK_EXPECT(S_TL, LEFT, OFF);
    Sense(false, false, false, false);
    TICK_EXPECT(S_TL, LEFT, OFF);
    TICK_EXPECT(S_TL, LEFT, OFF);
    TICK_EXPECT(S_CUF, FWD, UP);
    TICK_EXPECT(S_FWD, FWD, ON);   // activation ends, dust absent, front clear
    Sense(true, false, false, false);
    TICK_EXPECT(S_TL, LEFT, OFF);
    Sense(false, false, false, false);
    TICK_EXPECT(S_TL, LEFT, OFF);
    TICK_EXPECT(S_TL, LEFT, OFF);
    TICK_EXPECT(S_FWD, FWD, ON);   // not CleanUpForward
}

// ---------------------------------------------------------------------------
// Backward
// ---------------------------------------------------------------------------

// TC-C-20: Backward -> Backward [Left and Right and not Dust] (PR-14).
TEST_F(ControllerTest, BackwardContinuesWhileBothSidesBlocked) {
    EnterBackward();
    TICK_EXPECT(S_BW, BACK, OFF);
    Sense(false, true, true, false);  // front clearing does not end backward
    TICK_EXPECT(S_BW, BACK, OFF);
}

// TC-C-21: Backward -> TurnLeft [not Left], then forward (PR-4, PR-14).
TEST_F(ControllerTest, BackwardTurnsLeftWhenLeftClears) {
    EnterBackward();
    Sense(true, false, true, false);
    TICK_EXPECT(S_TL, LEFT, OFF);
    TICK_EXPECT(S_TL, LEFT, OFF);
    TICK_EXPECT(S_TL, LEFT, OFF);
    TICK_EXPECT(S_FWD, FWD, ON);
}

// TC-C-22: Backward with both sides clear uses left priority (PR-9, PR-14).
TEST_F(ControllerTest, BackwardPrefersLeftWhenBothSidesClear) {
    EnterBackward();
    Sense(true, false, false, false);
    TICK_EXPECT(S_TL, LEFT, OFF);
}

// TC-C-23: Backward -> TurnRight [Left and not Right] (PR-14).
TEST_F(ControllerTest, BackwardTurnsRightWhenOnlyRightClears) {
    EnterBackward();
    Sense(true, true, false, false);
    TICK_EXPECT(S_TR, RIGHT, OFF);
    Sense(false, false, false, false);
    TICK_EXPECT(S_TR, RIGHT, OFF);
    TICK_EXPECT(S_TR, RIGHT, OFF);
    TICK_EXPECT(S_FWD, FWD, ON);
}

// TC-C-24: In Backward a clear side is handled before dust; dust becomes
// dust_during_turn and the turn ends in clean_up (interp. 9; PR-17).
TEST_F(ControllerTest, BackwardClearSideBeatsDustLeft) {
    EnterBackward();
    Sense(true, false, true, true);
    TICK_EXPECT(S_TL, LEFT, OFF);
    Sense(false, false, false, false);
    TICK_EXPECT(S_TL, LEFT, OFF);
    TICK_EXPECT(S_TL, LEFT, OFF);
    TICK_EXPECT(S_CUF, FWD, UP);
}

// TC-C-25: Same for the right turn out of Backward (interp. 9).
TEST_F(ControllerTest, BackwardClearSideBeatsDustRight) {
    EnterBackward();
    Sense(true, true, false, true);
    TICK_EXPECT(S_TR, RIGHT, OFF);
    Sense(false, false, false, false);
    TICK_EXPECT(S_TR, RIGHT, OFF);
    TICK_EXPECT(S_TR, RIGHT, OFF);
    TICK_EXPECT(S_CUF, FWD, UP);
}

// ---------------------------------------------------------------------------
// CleanUpBackwardPause
// ---------------------------------------------------------------------------

// TC-C-26: Backward -> CleanUpBackwardPause [Left and Right and Dust]; one
// activation of 3 ticks, then backward again even if dust remains (PR-16; interp. 10).
TEST_F(ControllerTest, BackwardDustRunsOneActivationThenBackward) {
    EnterBackward();
    Sense(true, true, true, true);
    TICK_EXPECT(S_CUBP, STOP, UP);  // cleanup tick 1
    TICK_EXPECT(S_CUBP, STOP, UP);  // cleanup tick 2
    TICK_EXPECT(S_CUBP, STOP, UP);  // cleanup tick 3
    TICK_EXPECT(S_BW, BACK, OFF);   // limit reached although dust remains
    TICK_EXPECT(S_CUBP, STOP, UP);  // a later Backward tick starts a new activation
}

// TC-C-27: CleanUpBackwardPause -> Backward early when dust disappears (PR-11, PR-16).
TEST_F(ControllerTest, BackwardPauseEndsWhenDustGone) {
    EnterBackward();
    Sense(true, true, true, true);
    TICK_EXPECT(S_CUBP, STOP, UP);
    Sense(true, true, true, false);
    TICK_EXPECT(S_BW, BACK, OFF);
}

// ---------------------------------------------------------------------------
// CleanUpForward
// ---------------------------------------------------------------------------

// TC-C-28: CleanUpForward continues while dust remains; ends early when dust
// disappears and the front is clear -> Forward (PR-5, PR-11).
TEST_F(ControllerTest, CleanUpForwardEndsEarlyWhenDustGone) {
    EnterCleanUpForward();
    TICK_EXPECT(S_CUF, FWD, UP);   // cleanup tick 2
    Sense(false, false, false, false);
    TICK_EXPECT(S_FWD, FWD, ON);
}

// TC-C-29: When an activation reaches 3 ticks with dust remaining and the
// front clear, the next activation starts while moving forward (PR-11).
TEST_F(ControllerTest, CleanUpForwardRestartsActivationWhenDustRemains) {
    EnterCleanUpForward();          // tick 1
    TICK_EXPECT(S_CUF, FWD, UP);    // tick 2
    TICK_EXPECT(S_CUF, FWD, UP);    // tick 3
    TICK_EXPECT(S_CUF, FWD, UP);    // new activation, tick 1
    TICK_EXPECT(S_CUF, FWD, UP);
    TICK_EXPECT(S_CUF, FWD, UP);
    TICK_EXPECT(S_CUF, FWD, UP);
}

// TC-C-30: CleanUpForward -> CleanUpStopped [activation continues and Front] (PR-15).
TEST_F(ControllerTest, CleanUpForwardFrontObstacleStops) {
    EnterCleanUpStopped();
}

// TC-C-31: CleanUpForward -> CleanUpStopped [activation ends, Dust remains,
// and Front]: new activation starts while stopped (PR-15).
TEST_F(ControllerTest, CleanUpForwardLimitWithDustAndFrontStops) {
    EnterCleanUpForward();
    TICK_EXPECT(S_CUF, FWD, UP);
    TICK_EXPECT(S_CUF, FWD, UP);   // cleanup_count = 3
    Sense(true, false, false, true);
    TICK_EXPECT(S_CUS, STOP, UP);
}

// TC-C-32: CleanUpForward -> TurnLeft [ended, no Dust, Front, not Left] (PR-3).
TEST_F(ControllerTest, CleanUpForwardEndThenTurnLeft) {
    EnterCleanUpForward();
    Sense(true, false, false, false);
    TICK_EXPECT(S_TL, LEFT, OFF);
    TICK_EXPECT(S_TL, LEFT, OFF);
    TICK_EXPECT(S_TL, LEFT, OFF);
    Sense(false, false, false, false);
    TICK_EXPECT(S_FWD, FWD, ON);   // dust_during_turn started false
}

// TC-C-33: CleanUpForward -> TurnRight [ended, no Dust, Front, Left, not Right].
TEST_F(ControllerTest, CleanUpForwardEndThenTurnRight) {
    EnterCleanUpForward();
    Sense(true, true, false, false);
    TICK_EXPECT(S_TR, RIGHT, OFF);
}

// TC-C-34: CleanUpForward -> Backward [ended, no Dust, Front, Left, Right] (PR-4).
TEST_F(ControllerTest, CleanUpForwardEndThenBackward) {
    EnterCleanUpForward();
    Sense(true, true, true, false);
    TICK_EXPECT(S_BW, BACK, OFF);
}

// ---------------------------------------------------------------------------
// CleanUpStopped
// ---------------------------------------------------------------------------

// TC-C-35: CleanUpStopped keeps the same activation, then starts a new one
// while stopped when dust remains; it turns only after dust is gone (PR-15; interp. 11).
TEST_F(ControllerTest, CleanUpStoppedWaitsForDustToClear) {
    EnterCleanUpStopped();          // cleanup_count = 2
    TICK_EXPECT(S_CUS, STOP, UP);   // cleanup_count = 3
    TICK_EXPECT(S_CUS, STOP, UP);   // new activation, cleanup_count = 1
    TICK_EXPECT(S_CUS, STOP, UP);
    Sense(true, false, false, false);
    TICK_EXPECT(S_TL, LEFT, OFF);
}

// TC-C-36: CleanUpStopped stays stopped when the front clears while dust
// remains, including across an activation boundary (interp. 12).
TEST_F(ControllerTest, CleanUpStoppedStaysStoppedWhenFrontClears) {
    EnterCleanUpStopped();          // cleanup_count = 2
    Sense(false, false, false, true);
    TICK_EXPECT(S_CUS, STOP, UP);   // continuing, cleanup_count = 3
    TICK_EXPECT(S_CUS, STOP, UP);   // ended with dust: new activation while stopped
    Sense(false, false, false, false);
    TICK_EXPECT(S_FWD, FWD, ON);    // dust gone, front clear
}

// TC-C-37: CleanUpStopped -> TurnRight [ended, no Dust, Front, Left, not Right].
TEST_F(ControllerTest, CleanUpStoppedEndThenTurnRight) {
    EnterCleanUpStopped();
    Sense(true, true, false, false);
    TICK_EXPECT(S_TR, RIGHT, OFF);
}

// TC-C-38: CleanUpStopped -> Backward [ended, no Dust, Front, Left, Right].
TEST_F(ControllerTest, CleanUpStoppedEndThenBackward) {
    EnterCleanUpStopped();
    Sense(true, true, true, false);
    TICK_EXPECT(S_BW, BACK, OFF);
}

// ---------------------------------------------------------------------------
// Invariants over a long deterministic pseudo-random run
// ---------------------------------------------------------------------------

struct Expected {
    Direction dir;
    Clean clean;
};

Expected CommandsFor(ControllerState s) {
    switch (s) {
    case CONTROLLER_STATE_FORWARD: return {FWD, ON};
    case CONTROLLER_STATE_CLEAN_UP_FORWARD: return {FWD, UP};
    case CONTROLLER_STATE_CLEAN_UP_STOPPED: return {STOP, UP};
    case CONTROLLER_STATE_TURN_LEFT: return {LEFT, OFF};
    case CONTROLLER_STATE_TURN_RIGHT: return {RIGHT, OFF};
    case CONTROLLER_STATE_BACKWARD: return {BACK, OFF};
    case CONTROLLER_STATE_CLEAN_UP_BACKWARD_PAUSE: return {STOP, UP};
    }
    ADD_FAILURE() << "invalid state " << static_cast<int>(s);
    return {FWD, ON};
}

// TC-C-39: Over 5000 random ticks:
//  - every tick issues the commands of the resulting state (FSM "States" table);
//  - clean_off appears only while turning or backing up (PR-13);
//  - every turn issues exactly 3 turn commands (PR-10);
//  - a backward clean_up pause never exceeds 3 ticks (PR-11, PR-16).
TEST_F(ControllerTest, RandomRunKeepsFsmInvariants) {
    std::uint32_t seed = 12345u;
    auto next_bit = [&seed](std::uint32_t one_in) {
        seed = seed * 1664525u + 1013904223u;
        return ((seed >> 16) % one_in) == 0u;
    };

    ControllerState prev = Controller_GetState();
    int run = 1;  // consecutive ticks spent in `prev`
    int turns_completed = 0;
    for (int i = 0; i < 5000; ++i) {
        Sense(next_bit(3), next_bit(2), next_bit(2), next_bit(4));
        Controller();
        const ControllerState s = Controller_GetState();
        const Expected e = CommandsFor(s);
        ASSERT_EQ(CommandDirection_LastSent(), e.dir) << "tick " << i;
        ASSERT_EQ(CommandCleanerMode_LastSent(), e.clean) << "tick " << i;
        const bool off_allowed = (s == S_TL || s == S_TR || s == S_BW);
        ASSERT_EQ(CommandCleanerMode_LastSent() == OFF, off_allowed) << "tick " << i;

        if (s == prev) {
            ++run;
        } else {
            if (prev == S_TL || prev == S_TR) {
                ASSERT_EQ(run, 3) << "turn length when leaving at tick " << i;
                ++turns_completed;
            }
            run = 1;
        }
        if (s == S_CUBP) {
            ASSERT_LE(run, 3) << "backward pause length at tick " << i;
        }
        prev = s;
    }
    EXPECT_GT(turns_completed, 100);  // the run really exercised turning
}

}  // namespace
