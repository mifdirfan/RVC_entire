/*
 * rvc_types.h
 *
 * Data types shared across the RVC controller modules.
 * Source: artifacts/SA/data_dictionary.md, sections 1, 2 and 3.
 */
#ifndef RVC_TYPES_H
#define RVC_TYPES_H

#include <stdbool.h>

/* Direction / Direction Command: movement command to the motor. */
typedef enum {
    DIRECTION_FORWARD = 0,
    DIRECTION_BACKWARD,
    DIRECTION_TURN_LEFT,
    DIRECTION_TURN_RIGHT,
    DIRECTION_STOP
} Direction;

/* Clean / Clean Command: cleaner mode command to the cleaner. */
typedef enum {
    CLEAN_OFF = 0,
    CLEAN_ON,
    CLEAN_UP
} Clean;

/*
 * Latest Sensor Values (composite of D1 Latest Sensor Values).
 * true means detected, false means not detected.
 */
typedef struct {
    bool front_obstacle;
    bool left_obstacle;
    bool right_obstacle;
    bool dust_detected;
} SensorValues;

#endif /* RVC_TYPES_H */
