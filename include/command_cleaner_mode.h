/*
 * command_cleaner_mode.h
 *
 * Structure Chart module CommandCleanerMode (SA Process 3.2).
 * Sends Clean to the cleaner as the received Clean Command.
 * Hardware cleaner control is out of scope (PR-6); the value delivered to the
 * cleaner is kept so it can be observed.
 */
#ifndef COMMAND_CLEANER_MODE_H
#define COMMAND_CLEANER_MODE_H

#include "rvc_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Clean = Clean Command; SEND Clean TO Cleaner. */
void CommandCleanerMode(Clean clean_command);

/* The Clean mode most recently sent to the cleaner (cleaner-side observation). */
Clean CommandCleanerMode_LastSent(void);

#ifdef __cplusplus
}
#endif

#endif /* COMMAND_CLEANER_MODE_H */
