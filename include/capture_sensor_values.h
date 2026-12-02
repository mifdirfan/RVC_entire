/*
 * capture_sensor_values.h
 *
 * Structure Chart module CaptureSensorValues (SA Process 1).
 * Services arrived sensor samples by calling only the update modules
 * whose new samples are available.
 */
#ifndef CAPTURE_SENSOR_VALUES_H
#define CAPTURE_SENSOR_VALUES_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Sensor samples awaiting service. An *_arrived flag tells whether a new
 * sample of that sensor has arrived (front: interrupt; left, right, dust:
 * periodic). The matching value is the boolean Sensor Input.
 */
typedef struct {
    bool front_arrived;
    bool front_sensor_input;
    bool left_arrived;
    bool left_sensor_input;
    bool right_arrived;
    bool right_sensor_input;
    bool dust_arrived;
    bool dust_sensor_input;
} SensorSamples;

/* Apply every arrived sample to D1. A NULL pointer is ignored. */
void CaptureSensorValues(const SensorSamples *samples);

#ifdef __cplusplus
}
#endif

#endif /* CAPTURE_SENSOR_VALUES_H */
