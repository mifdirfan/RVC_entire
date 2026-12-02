/*
 * generate_tick.h
 *
 * Structure Chart module GenerateTick (SA Process 2.1).
 * Each completed call to GenerateTick means one Tick has occurred.
 * The time between ticks is TBD (data dictionary); pacing belongs to the caller.
 */
#ifndef GENERATE_TICK_H
#define GENERATE_TICK_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Reset the tick count to zero (no tick has occurred yet). */
void GenerateTick_Init(void);

/* Produce one internal Tick. */
void GenerateTick(void);

/* Number of ticks produced since GenerateTick_Init. Wraps modulo 2^32. */
uint32_t GenerateTick_Count(void);

#ifdef __cplusplus
}
#endif

#endif /* GENERATE_TICK_H */
