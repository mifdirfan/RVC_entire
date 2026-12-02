/*
 * command_direction.h
 *
 * Structure Chart module CommandDirection (SA Process 3.1).
 * Sends Direction to the motor as the received Direction Command.
 * Hardware motor control is out of scope (PR-6); the value delivered to the
 * motor is kept so it can be observed.
 */
#ifndef COMMAND_DIRECTION_H
#define COMMAND_DIRECTION_H

#include "rvc_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Direction = Direction Command; SEND Direction TO Motor. */
void CommandDirection(Direction direction_command);

/* The Direction most recently sent to the motor (motor-side observation). */
Direction CommandDirection_LastSent(void);

#ifdef __cplusplus
}
#endif

#endif /* COMMAND_DIRECTION_H */
