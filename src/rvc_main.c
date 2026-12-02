/*
 * rvc_main.c
 *
 * Structure Chart module Main. Order on each tick (Structure Chart section 3):
 *   1. GenerateTick
 *   2. CaptureSensorValues, only when at least one sample arrived
 *   3. Controller (which reads D1 and issues both commands)
 *
 * Reading the motor/cleaner side of CommandDirection/CommandCleanerMode and
 * Controller_GetState is host observation for reporting only; it does not
 * feed back into control.
 */
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "capture_sensor_values.h"
#include "command_cleaner_mode.h"
#include "command_direction.h"
#include "controller.h"
#include "generate_tick.h"
#include "rvc_main.h"
#include "sensor_store.h"

#define RVC_MAIN_LINE_MAX 256

static const char *const kStateNames[] = {
    [CONTROLLER_STATE_FORWARD] = "Forward",
    [CONTROLLER_STATE_CLEAN_UP_FORWARD] = "CleanUpForward",
    [CONTROLLER_STATE_CLEAN_UP_STOPPED] = "CleanUpStopped",
    [CONTROLLER_STATE_TURN_LEFT] = "TurnLeft",
    [CONTROLLER_STATE_TURN_RIGHT] = "TurnRight",
    [CONTROLLER_STATE_BACKWARD] = "Backward",
    [CONTROLLER_STATE_CLEAN_UP_BACKWARD_PAUSE] = "CleanUpBackwardPause",
};

static const char *const kDirectionNames[] = {
    [DIRECTION_FORWARD] = "forward",
    [DIRECTION_BACKWARD] = "backward",
    [DIRECTION_TURN_LEFT] = "turn_left",
    [DIRECTION_TURN_RIGHT] = "turn_right",
    [DIRECTION_STOP] = "stop",
};

static const char *const kCleanNames[] = {
    [CLEAN_OFF] = "clean_off",
    [CLEAN_ON] = "clean_on",
    [CLEAN_UP] = "clean_up",
};

static void ReportTick(FILE *out)
{
    fprintf(out, "tick=%lu state=%s direction=%s clean=%s\n",
            (unsigned long)GenerateTick_Count(),
            kStateNames[Controller_GetState()],
            kDirectionNames[CommandDirection_LastSent()],
            kCleanNames[CommandCleanerMode_LastSent()]);
}

/* Parse one token: "1" / "0" = arrived with that value, "-" = no new sample. */
static bool ParseToken(const char *token, bool *arrived, bool *value)
{
    bool ok = true;
    if (strcmp(token, "1") == 0) {
        *arrived = true;
        *value = true;
    } else if (strcmp(token, "0") == 0) {
        *arrived = true;
        *value = false;
    } else if (strcmp(token, "-") == 0) {
        *arrived = false;
        *value = false;
    } else {
        ok = false;
    }
    return ok;
}

static bool ParseSamples(const char *line, SensorSamples *s)
{
    char t[4][8];
    char extra;
    const int n = sscanf(line, "%7s %7s %7s %7s %c", t[0], t[1], t[2], t[3], &extra);
    if (n != 4) {
        return false;
    }
    return ParseToken(t[0], &s->front_arrived, &s->front_sensor_input) &&
           ParseToken(t[1], &s->left_arrived, &s->left_sensor_input) &&
           ParseToken(t[2], &s->right_arrived, &s->right_sensor_input) &&
           ParseToken(t[3], &s->dust_arrived, &s->dust_sensor_input);
}

static bool IsBlankOrComment(const char *line)
{
    const char first = line[strspn(line, " \t\r\n")];
    return (first == '\0') || (first == '#');
}

int RvcMain_Run(FILE *in, FILE *out)
{
    char line[RVC_MAIN_LINE_MAX];
    unsigned long line_no = 0u;

    if ((in == NULL) || (out == NULL)) {
        return RVC_MAIN_ERR_ARGS;
    }

    /* Begin automatic cleaning. */
    SensorStore_Init();
    GenerateTick_Init();
    Controller_Init();
    ReportTick(out);

    while (fgets(line, (int)sizeof line, in) != NULL) {
        SensorSamples samples;
        line_no++;
        if (IsBlankOrComment(line)) {
            continue;
        }
        if (!ParseSamples(line, &samples)) {
            fprintf(out, "error: line %lu: expected four tokens of 0, 1 or -\n", line_no);
            return RVC_MAIN_ERR_INPUT;
        }

        GenerateTick();
        if (samples.front_arrived || samples.left_arrived ||
            samples.right_arrived || samples.dust_arrived) {
            CaptureSensorValues(&samples);
        }
        Controller();
        ReportTick(out);
    }
    return RVC_MAIN_OK;
}
