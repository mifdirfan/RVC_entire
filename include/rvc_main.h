/*
 * rvc_main.h
 *
 * Structure Chart module Main (SA Process 0; Process 2 tick cycle).
 * Starts automatic cleaning and, for every tick, coordinates:
 *   GenerateTick -> CaptureSensorValues (only if a sample arrived) -> Controller
 *
 * Host environment: hardware is out of scope (PR-6), so sensor arrivals are
 * read from a text stream and the commands delivered to the motor and cleaner
 * are written to a text stream.
 *
 * Input: one line per tick with four tokens "F L R D" (front, left, right,
 * dust). Each token is "1" (detected), "0" (not detected) or "-" (no new
 * sample of that sensor this tick). Blank lines and lines whose first
 * non-blank character is '#' are ignored and produce no tick.
 *
 * Output: one line for the start of automatic cleaning (tick=0) and one line
 * per tick:  "tick=<n> state=<State> direction=<dir> clean=<mode>"
 */
#ifndef RVC_MAIN_H
#define RVC_MAIN_H

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RVC_MAIN_OK 0
#define RVC_MAIN_ERR_INPUT 1
#define RVC_MAIN_ERR_ARGS 2

/* Run automatic cleaning over every tick in `in`. Returns an RVC_MAIN_* code. */
int RvcMain_Run(FILE *in, FILE *out);

#ifdef __cplusplus
}
#endif

#endif /* RVC_MAIN_H */
