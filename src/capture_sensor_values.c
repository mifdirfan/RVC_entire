/*
 * capture_sensor_values.c
 *
 * SA Process 1. Calls an update module only when that sensor's sample arrived.
 */
#include <stddef.h>

#include "capture_sensor_values.h"
#include "sensor_store.h"

void CaptureSensorValues(const SensorSamples *samples)
{
    if (samples == NULL) {
        return;
    }
    if (samples->front_arrived) {
        UpdateFrontSensor(samples->front_sensor_input);
    }
    if (samples->left_arrived) {
        UpdateLeftSensor(samples->left_sensor_input);
    }
    if (samples->right_arrived) {
        UpdateRightSensor(samples->right_sensor_input);
    }
    if (samples->dust_arrived) {
        UpdateDustSensor(samples->dust_sensor_input);
    }
}
