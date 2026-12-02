/*
 * controller.c
 *
 * SA Process 2.2.2 Control Cleaning Behavior, executed as the Level 4 FSM
 * (artifacts/SA/DFD/dfd_level_4_fsm.md). All FSM data is file-local.
 *
 * Decision order per state follows the transition table and the Process 2.2.2
 * pseudocode: front before dust in Forward, clear side before dust in Backward,
 * left before right whenever both turns are possible.
 */
#include <stdint.h>

#include "controller.h"
#include "issue_actuator_commands.h"
#include "sensor_store.h"

static ControllerState state;
static uint8_t turn_count;
static uint8_t cleanup_count;
static bool dust_during_turn;
static Direction direction_command;
static Clean clean_command;

static void SetCommands(Direction direction, Clean clean)
{
    direction_command = direction;
    clean_command = clean;
}

/* Enter Forward / forward, clean_on. */
static void EnterForward(void)
{
    state = CONTROLLER_STATE_FORWARD;
    SetCommands(DIRECTION_FORWARD, CLEAN_ON);
}

/* Enter Backward / backward, clean_off. */
static void EnterBackward(void)
{
    state = CONTROLLER_STATE_BACKWARD;
    SetCommands(DIRECTION_BACKWARD, CLEAN_OFF);
}

/* Start a turn: turn_count = 1, dust_during_turn = Dust, turn command, clean_off. */
static void StartTurn(ControllerState turn_state, Direction turn_direction, bool dust)
{
    state = turn_state;
    turn_count = 1u;
    dust_during_turn = dust;
    SetCommands(turn_direction, CLEAN_OFF);
}

/* Start a clean_up activation: cleanup_count = 1, clean_up. */
static void StartCleanUp(ControllerState cleanup_state, Direction direction)
{
    state = cleanup_state;
    cleanup_count = 1u;
    SetCommands(direction, CLEAN_UP);
}

/*
 * Obstacle avoidance once the front is blocked (Forward, and the end of a
 * clean_up activation without dust): turn left, else turn right, else backward.
 */
static void AvoidFrontObstacle(const SensorValues *v)
{
    if (!v->left_obstacle) {
        StartTurn(CONTROLLER_STATE_TURN_LEFT, DIRECTION_TURN_LEFT, v->dust_detected);
    } else if (!v->right_obstacle) {
        StartTurn(CONTROLLER_STATE_TURN_RIGHT, DIRECTION_TURN_RIGHT, v->dust_detected);
    } else {
        EnterBackward();
    }
}

static void HandleForward(const SensorValues *v)
{
    if (v->front_obstacle) {
        AvoidFrontObstacle(v);
    } else if (v->dust_detected) {
        StartCleanUp(CONTROLLER_STATE_CLEAN_UP_FORWARD, DIRECTION_FORWARD);
    } else {
        EnterForward();
    }
}

static void HandleTurn(const SensorValues *v)
{
    if (v->dust_detected) {
        dust_during_turn = true;
    }
    if (turn_count < CONTROLLER_TURN_TICKS) {
        turn_count++;
        SetCommands((state == CONTROLLER_STATE_TURN_LEFT) ? DIRECTION_TURN_LEFT
                                                          : DIRECTION_TURN_RIGHT,
                    CLEAN_OFF);
    } else {
        const bool dust_seen = dust_during_turn;
        dust_during_turn = false;
        if (dust_seen) {
            StartCleanUp(CONTROLLER_STATE_CLEAN_UP_FORWARD, DIRECTION_FORWARD);
        } else {
            EnterForward();
        }
    }
}

static void HandleBackward(const SensorValues *v)
{
    if (!v->left_obstacle) {
        StartTurn(CONTROLLER_STATE_TURN_LEFT, DIRECTION_TURN_LEFT, v->dust_detected);
    } else if (!v->right_obstacle) {
        StartTurn(CONTROLLER_STATE_TURN_RIGHT, DIRECTION_TURN_RIGHT, v->dust_detected);
    } else if (v->dust_detected) {
        StartCleanUp(CONTROLLER_STATE_CLEAN_UP_BACKWARD_PAUSE, DIRECTION_STOP);
    } else {
        EnterBackward();
    }
}

static void HandleCleanUpBackwardPause(const SensorValues *v)
{
    if ((cleanup_count >= CONTROLLER_CLEANUP_MAX_TICKS) || !v->dust_detected) {
        EnterBackward();
    } else {
        cleanup_count++;
        SetCommands(DIRECTION_STOP, CLEAN_UP);
    }
}

/* CleanUpForward and CleanUpStopped share one decision order (Process 2.2.2). */
static void HandleCleanUpForwardOrStopped(const SensorValues *v)
{
    const bool activation_ended =
        (cleanup_count >= CONTROLLER_CLEANUP_MAX_TICKS) || !v->dust_detected;
    const bool must_stay_stopped =
        (state == CONTROLLER_STATE_CLEAN_UP_STOPPED) || v->front_obstacle;

    if (!activation_ended) {
        /* Same activation continues. */
        cleanup_count++;
        if (must_stay_stopped) {
            state = CONTROLLER_STATE_CLEAN_UP_STOPPED;
            SetCommands(DIRECTION_STOP, CLEAN_UP);
        } else {
            SetCommands(DIRECTION_FORWARD, CLEAN_UP);
        }
    } else if (v->dust_detected) {
        /* Activation ended at the 3-tick limit and dust remains: next activation. */
        if (must_stay_stopped) {
            StartCleanUp(CONTROLLER_STATE_CLEAN_UP_STOPPED, DIRECTION_STOP);
        } else {
            StartCleanUp(CONTROLLER_STATE_CLEAN_UP_FORWARD, DIRECTION_FORWARD);
        }
    } else if (v->front_obstacle) {
        /* Dust is absent here, so a resulting turn starts with dust_during_turn false. */
        AvoidFrontObstacle(v);
    } else {
        EnterForward();
    }
}

void Controller_Init(void)
{
    turn_count = 0u;
    cleanup_count = 0u;
    dust_during_turn = false;
    EnterForward();
    IssueActuatorCommands(direction_command, clean_command);
}

void Controller(void)
{
    const SensorValues v = ReadLatestSensorValues();

    switch (state) {
    case CONTROLLER_STATE_FORWARD:
        HandleForward(&v);
        break;
    case CONTROLLER_STATE_TURN_LEFT:
    case CONTROLLER_STATE_TURN_RIGHT:
        HandleTurn(&v);
        break;
    case CONTROLLER_STATE_BACKWARD:
        HandleBackward(&v);
        break;
    case CONTROLLER_STATE_CLEAN_UP_BACKWARD_PAUSE:
        HandleCleanUpBackwardPause(&v);
        break;
    case CONTROLLER_STATE_CLEAN_UP_FORWARD:
    case CONTROLLER_STATE_CLEAN_UP_STOPPED:
        HandleCleanUpForwardOrStopped(&v);
        break;
    }

    IssueActuatorCommands(direction_command, clean_command);
}

ControllerState Controller_GetState(void)
{
    return state;
}
