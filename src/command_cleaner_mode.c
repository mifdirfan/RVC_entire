/*
 * command_cleaner_mode.c
 *
 * SA Process 3.2. Delivers the Clean Command without changing it.
 */
#include "command_cleaner_mode.h"

static Clean cleaner_mode = CLEAN_ON;

void CommandCleanerMode(Clean clean_command)
{
    cleaner_mode = clean_command;
}

Clean CommandCleanerMode_LastSent(void)
{
    return cleaner_mode;
}
