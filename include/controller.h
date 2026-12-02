/*
 * controller.h
 *
 * Structure Chart module Controller (SA Process 2.2.2, Level 4 FSM).
 * Hides the FSM state, turn_count, cleanup_count and dust_during_turn.
 * Each call to Controller executes one FSM transition for one Tick:
 *   1. ReadLatestSensorValues
 *   2. evaluate one transition
 *   3. IssueActuatorCommands(Direction Command, Clean Command)
 */
#ifndef CONTROLLER_H
#define CONTROLLER_H

#ifdef __cplusplus
extern "C" {
#endif

/* FSM states (artifacts/SA/DFD/dfd_level_4_fsm.md, "States"). */
typedef enum {
    CONTROLLER_STATE_FORWARD = 0,
    CONTROLLER_STATE_CLEAN_UP_FORWARD,
    CONTROLLER_STATE_CLEAN_UP_STOPPED,
    CONTROLLER_STATE_TURN_LEFT,
    CONTROLLER_STATE_TURN_RIGHT,
    CONTROLLER_STATE_BACKWARD,
    CONTROLLER_STATE_CLEAN_UP_BACKWARD_PAUSE
} ControllerState;

/* Ticks in one turn (PR-10) and maximum ticks in one clean_up activation (PR-11). */
#define CONTROLLER_TURN_TICKS 3u
#define CONTROLLER_CLEANUP_MAX_TICKS 3u

/*
 * Begin automatic cleaning: enter Forward with all counters cleared and
 * issue Direction Command = forward, Clean Command = clean_on.
 */
void Controller_Init(void);

/* Execute one FSM transition for the current Tick. */
void Controller(void);

/* Current FSM state (read-only observation for tests and the host program). */
ControllerState Controller_GetState(void);

#ifdef __cplusplus
}
#endif

#endif /* CONTROLLER_H */
