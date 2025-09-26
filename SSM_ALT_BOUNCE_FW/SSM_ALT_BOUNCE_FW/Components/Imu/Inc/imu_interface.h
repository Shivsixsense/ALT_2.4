/**
 * imu_interface.h
 *
 *  Created on: Nov 27th, 2023
 *      Author: Somen Kr Das
 * 
 * @brief:  Interfaces for driver level IMU device
 */
#pragma once

/** imu interface status types */
typedef enum imu_status_type_e
{
    IMU_OK = 0,
    IMU_ERROR = 1,
} imu_status_type;


/******************************************************************************
 * Global Function Definations
 *****************************************************************************/

/**
 * @brief initialize the Intertial Measuring Unit
 * @note Application will have a abstruction from the Driver level IMU unit.
 * Only inferfaces will be called by the application
 */
int init_imu(void);

/**
 * @brief Get vehicle Battery Voltage
 * @return voltage float
*/
float get_battery_voltage(void);
int GetBattStatus(void);
void lis2dh12_read_data_polling(void);
void accelero_setup(void);
float GetAccelerationOfX(void);
float GetAccelerationOfY(void);
float GetAccelerationOfZ(void);
float GetBattVolt(void);
float GetFlvAdcCount(void);
int GetFuelLevel(void);
char *get_JsonAlertData_string(const char* header, const char* fotter);
