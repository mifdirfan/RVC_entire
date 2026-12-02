/*
 * generate_tick.c
 *
 * SA Process 2.1. The tick count is file-local; callers only see the count.
 */
#include "generate_tick.h"

static uint32_t tick_count;

void GenerateTick_Init(void)
{
    tick_count = 0u;
}

void GenerateTick(void)
{
    tick_count++;
}

uint32_t GenerateTick_Count(void)
{
    return tick_count;
}
