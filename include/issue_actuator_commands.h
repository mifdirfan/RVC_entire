/*
 * issue_actuator_commands.h
 *
 * Structure Chart module IssueActuatorCommands (SA Process 3).
 * Delivers both selected commands: calls CommandDirection, then
 * CommandCleanerMode. It does not choose or change a command.
 */
#ifndef ISSUE_ACTUATOR_COMMANDS_H
#define ISSUE_ACTUATOR_COMMANDS_H

#include "rvc_types.h"

#ifdef __cplusplus
extern "C" {
#endif

void IssueActuatorCommands(Direction direction_command, Clean clean_command);

#ifdef __cplusplus
}
#endif

#endif /* ISSUE_ACTUATOR_COMMANDS_H */
