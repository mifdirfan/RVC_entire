/*
 * issue_actuator_commands.c
 *
 * SA Process 3. Passes each command to its actuator module, direction first.
 */
#include "issue_actuator_commands.h"
#include "command_cleaner_mode.h"
#include "command_direction.h"

void IssueActuatorCommands(Direction direction_command, Clean clean_command)
{
    CommandDirection(direction_command);
    CommandCleanerMode(clean_command);
}
