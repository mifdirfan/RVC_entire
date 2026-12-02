/*
 * command_direction.c
 *
 * SA Process 3.1. Delivers the Direction Command without changing it.
 */
#include "command_direction.h"

static Direction motor_direction = DIRECTION_FORWARD;

void CommandDirection(Direction direction_command)
{
    motor_direction = direction_command;
}

Direction CommandDirection_LastSent(void)
{
    return motor_direction;
}
