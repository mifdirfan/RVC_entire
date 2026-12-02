/*
 * sensor_store.h
 *
 * Hidden store D1 Latest Sensor Values and the only five modules that access it.
 *
 * Structure Chart modules:
 *   UpdateFrontSensor      (SA 1.1)
 *   UpdateLeftSensor       (SA 1.2)
 *   UpdateRightSensor      (SA 1.3)
 *   UpdateDustSensor       (SA 1.4)
 *   ReadLatestSensorValues (SA 2.2.1)
 */
#ifndef SENSOR_STORE_H
#define SENSOR_STORE_H

#include <stdbool.h>
#include "rvc_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Set every stored value to false (D1 initial value, data dictionary section 3). */
void SensorStore_Init(void);

/* Replace only the stored Front Obstacle with the new interrupt sample. */
void UpdateFrontSensor(bool front_sensor_input);

/* Replace only the stored Left Obstacle with the new periodic sample. */
void UpdateLeftSensor(bool left_sensor_input);

/* Replace only the stored Right Obstacle with the new periodic sample. */
void UpdateRightSensor(bool right_sensor_input);

/* Replace only the stored Dust Detected with the new periodic sample. */
void UpdateDustSensor(bool dust_sensor_input);

/* Return the four stored values without changing them. */
SensorValues ReadLatestSensorValues(void);

#ifdef __cplusplus
}
#endif

#endif /* SENSOR_STORE_H */
