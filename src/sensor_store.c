/*
 * sensor_store.c
 *
 * D1 Latest Sensor Values. The store is file-local so that only the five
 * Structure Chart modules below can access it (information hiding).
 */
#include "sensor_store.h"

static SensorValues latest_sensor_values;

void SensorStore_Init(void)
{
    latest_sensor_values.front_obstacle = false;
    latest_sensor_values.left_obstacle = false;
    latest_sensor_values.right_obstacle = false;
    latest_sensor_values.dust_detected = false;
}

/* SA 1.1: D1.Front Obstacle = Front Sensor Input */
void UpdateFrontSensor(bool front_sensor_input)
{
    latest_sensor_values.front_obstacle = front_sensor_input;
}

/* SA 1.2: D1.Left Obstacle = Left Sensor Input */
void UpdateLeftSensor(bool left_sensor_input)
{
    latest_sensor_values.left_obstacle = left_sensor_input;
}

/* SA 1.3: D1.Right Obstacle = Right Sensor Input */
void UpdateRightSensor(bool right_sensor_input)
{
    latest_sensor_values.right_obstacle = right_sensor_input;
}

/* SA 1.4: D1.Dust Detected = Dust Sensor Input */
void UpdateDustSensor(bool dust_sensor_input)
{
    latest_sensor_values.dust_detected = dust_sensor_input;
}

/* SA 2.2.1: pass the four stored values on unchanged. */
SensorValues ReadLatestSensorValues(void)
{
    return latest_sensor_values;
}
