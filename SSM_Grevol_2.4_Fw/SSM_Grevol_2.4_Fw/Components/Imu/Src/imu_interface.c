/**
 * imu_interface.c
 *
 *  Created on: Nov 27th, 2023
 *      Author: Somen Kr Das
 *
 * @brief:  Interfaces for driver level IMU device
 */

#include "system_types.h"
#include "gsm_com.h"
#include "imu_interface.h"
#include "FreeRTOS.h"
#include "task.h"
#include "string.h"
#include "math.h"
#include <stdio.h>

/******************************************************************************
 * Marco Defs
 *****************************************************************************/

/******************************************************************************
 * Type Defs
 *****************************************************************************/

extern ADC_HandleTypeDef hadc1;
extern IWDG_HandleTypeDef hiwdg;
/******************************************************************************
 * Global variables
 *****************************************************************************/

uint8_t batt_count=0,MainBattPlugged=1;
uint8_t BattStatus = 0;
uint32_t adc_val, batt_avg=0, prev_batt_voltg=0;
volatile float batt_volt=0,batt_voltg=0,g=0;
uint8_t auxiliary = 0, primary = 1, JustPlugged = 1;
/******************************************************************************
 * Local variables
 *****************************************************************************/

/******************************************************************************
 * Local Function Prototypes
 *****************************************************************************/

float MAP(float au32_IN, float au32_INmin, float au32_INmax, float au32_OUTmin, float au32_OUTmax);

/**
 * @brief IMU device runtime task
*/
static void imu_runtime_task(void *args);
void flv_channel_config(void);
void batt_channel_config(void);
void batt_measurement(void);
void FLV_measurement(void);

/******************************************************************************
 * Global Function Definations
 *****************************************************************************/

/**
 * @brief initialize the Intertial Measuring Unit
 * @note Application will have a abstruction from the Driver level IMU unit.
 * Only inferfaces will be called by the application
 */
int init_imu(void)
{
    /* create isotp rx task to handle rx can frames */
    if (xTaskCreate(imu_runtime_task, "imu_runtime_task", 1024, NULL, IMU_RUNTIME_TASK_PRIORITY, NULL) != pdPASS)
    {
        /* something serious is wrong */
        return IMU_ERROR;
    }
    return IMU_OK;
}

/**
 * @brief Get vehicle Battery Voltage
 * @return voltage float
*/
float get_battery_voltage(void)
{
    return batt_volt;
}

/******************************************************************************
 * Local Function Definations
 *****************************************************************************/

/**
 * @brief IMU device runtime task
*/
static void imu_runtime_task(void *args)
{


    for (;;)
    {
    	HAL_IWDG_Refresh(&hiwdg);
    	HAL_ADC_Start_DMA(&hadc1,((uint32_t*)adc_val),1);
        batt_measurement( );
        vTaskDelay(pdMS_TO_TICKS(40));
    }

    /* Unexpected exit happend */
    vTaskDelete(NULL);
}



void batt_measurement(void)
{

	  if(batt_count>50)
      {
		 batt_avg=batt_avg+prev_batt_voltg;
		 batt_voltg=batt_avg/batt_count;
		 batt_volt=batt_voltg;
		 batt_volt=batt_volt/120;
		if (( batt_volt < 5 ) && ( auxiliary == 0 ))
		{
		   MainBattPlugged = 0;
		   primary = 0;
		   auxiliary = 1;
		}
		else if (( batt_volt > 5 ) && ( primary == 0 ))
		{
		   MainBattPlugged = 1;
		   primary = 1;
		   auxiliary = 0;
		   HAL_NVIC_SystemReset();
		}

  		 batt_count=0;
		 batt_avg=0;
	  }
	  else
	  {
		batt_avg=batt_avg+adc_val;
		batt_count++;
	  }
}



float GetBattVolt(void)
{
	return batt_volt;
}


int IsMainBattPlugged(void)
{
	return MainBattPlugged;
}
