#include "dev_appl.h"
#include "app_ota.h"
#include "storage.h"
#include "dev_appl_cfg.h"
#include "cmsis_os.h"
#include "system_logging.h"
#include "gsm_com.h"
#include "imu_interface.h"
#include "system_types.h"
#include "stdlib.h"
#include "can_interface.h"
#include "flash.h"
#include "Grevol.h"

/******************************************************************************
 * Marco Defs
 *****************************************************************************/

/* Debug Log tag */
#define TAG "APPL "

/******************************************************************************
 * Type Defs
 *****************************************************************************/

/* dev_appl_rutime_info_t */
typedef struct dev_appl_rutime_info_t
{
    char JSON_Str[3072];
    char FlashFrame[512];
    char LastUpdatedTime[20];
    char GetRqData[255];
} dev_appl_rutime_info;

char GetReqData[255];
char CtrlImbBuff[10];
/******************************************************************************
 * Global variables
 *****************************************************************************/

dev_appl_rutime_info appl_runtime_data;

extern IWDG_HandleTypeDef hiwdg;
extern Gsm_Runtime_info gsm_run_info;
extern gps_DataTypeDef gps_data_get;
extern BmsDataString BmsData;
extern uint8_t post_scheduler;
extern uint8_t MctrlImb_ack;

/******************************************************************************
 * Local variables
 *****************************************************************************/

const char content_type[] = "application/vnd.kafka.json.v2+json\"";
uint8_t PostErrCount = 0,GpsErrorCnt = 0;
uint8_t PostScheduler = 30;
uint8_t imb = 0 ,CtrlImb = 0;
uint64_t imb_flash_status = 0;
uint64_t first_int = 1;


const char imb_status_str[3][15] = {
    "False",
    "True",
    "Not Registered",
};

const char batt_status_str[2][10] = {
   "AUXILARY",
   "PRIMARY"
};

/******************************************************************************
 * LOCAL FUNCTION PROTOTYPES
 *****************************************************************************/

static void device_can_task(void *args);
static void GpsHandler(void);
static void device_error_handler(void);
char *create_can_data_JSON_string(const char *header, const char *fotter);
int GetImbStatus(void);
/******************************************************************************
 * GLOBAL FUNCTION DEFINATIONS
 ******************************************************************************/



/**
 * @brief start CAN Component
 * @retval 0 OK. 1 NOT_OK
 */
int start_can_component(void)
{
    if (xTaskCreate(device_can_task, "device_can_task",
                    2048, NULL, CAN_RUNTIME_TASK_PRIORITY, NULL) != pdPASS)
    {
        return 1;
    }

    return 0;
}

/**
 * @brief start device application
 * @retval 0 OK. 1 NOT_OK
 */

void StartDefaultTask(void *argument)
{
	Flash_Read_Data(FLASH_USER_START_ADDR +  2048 * 2 , &first_int, 1);

	if(first_int != 0)
	{
		first_int = 0;
		Flash_Write_Data(FLASH_USER_START_ADDR +  2048 * 2 , &first_int , 1);
		vTaskDelay(pdMS_TO_TICKS(10));
		Flash_Write_Data(FLASH_USER_START_ADDR +  2048 , &imb_flash_status , 1);
		vTaskDelay(pdMS_TO_TICKS(10));
	}
	else
	{
	   Flash_Read_Data(FLASH_USER_START_ADDR +  2048 , &imb_flash_status, 1);
		vTaskDelay(pdMS_TO_TICKS(10));
	}


	start_can_component();
	/* Start gsm module */

	init_gsm_module();

    set_clock_in_rtc();
	/* init storage system */
	init_storage();

	//init_device_ota();

    for (;;)
    {
        initRTC();
 	    HAL_IWDG_Refresh(&hiwdg);
        if(post_scheduler > PostScheduler)
		{
        	memset(appl_runtime_data.GetRqData,0,255);
			if(Send_httpGet(appl_runtime_data.GetRqData,gsm_run_info.imei) == GSM_OK)
			{
				memset(CtrlImbBuff,0,10);
				memset(GetReqData,0,255);
				strcpy(GetReqData,appl_runtime_data.GetRqData);
				parse_data(GetReqData,CtrlImbBuff,15,"\"");
				if(strstr((CtrlImbBuff),"T") || strstr(CtrlImbBuff, "t"))
				{
					CtrlImb = 1;
					if(imb_flash_status == 0)
					{
						imb_flash_status = 1;
						Flash_Write_Data(FLASH_USER_START_ADDR +  2048 , &imb_flash_status , 1);
					}

				}
				else if(strstr((CtrlImbBuff),"F") || strstr(CtrlImbBuff, "f"))
				{
					CtrlImb = 0;
					if(imb_flash_status == 1)
					{
						imb_flash_status = 0;
						Flash_Write_Data(FLASH_USER_START_ADDR +  2048 , &imb_flash_status , 1);
					}
				}
				else
				{
					CtrlImb = 0;
				}

				memset(CtrlImbBuff,0,10);
				memset(GetReqData,0,255);
				strcpy(GetReqData,appl_runtime_data.GetRqData);
				parse_data(GetReqData,CtrlImbBuff,19,"\"");
			    if((strstr(CtrlImbBuff, "T")) || strstr(CtrlImbBuff, "t"))
				{
					imb = 1;
				}

			    memset(CtrlImbBuff,0,10);
				memset(GetReqData,0,255);
				strcpy(GetReqData,appl_runtime_data.GetRqData);
				parse_data(GetReqData,CtrlImbBuff,23,"\"");
				if((strstr(CtrlImbBuff, "T")) || strstr(CtrlImbBuff, "t"))
				{
					imb = 0;
				}

			}
			else
			{
				imb=2;
				CtrlImb = 2;
			}
			if (Send_httpPost(create_can_data_JSON_string("{","}")) != GSM_OK)
			{
				post_scheduler=0;
			}
			else
			{
				post_scheduler=0;
			    strcpy(appl_runtime_data.LastUpdatedTime ,get_time_string());
			}

		    vTaskDelay(pdMS_TO_TICKS(1000));


		    run_device_ota();
		    vTaskDelay(pdMS_TO_TICKS(100));



		}
        GpsHandler( );
        vTaskDelay(pdMS_TO_TICKS(100));
       	device_error_handler();
    	vTaskDelay(pdMS_TO_TICKS(500));
    }

    /* Unexpected exit of task */
    vTaskDelete(NULL);
}


/**
 * @brief start device can task
 * @retval 0 OK. 1 NOT_OK
 */
static void device_can_task(void *args)
{
   initialise_can_interface();

   initialise_Quantum_Bms();
	 for(;;)
	 {
       vTaskDelay(pdMS_TO_TICKS(10));
	 }
  /* Unexpected exit of task */
  vTaskDelete(NULL);
}

/**
 * @brief device GPS handler
 */
static void GpsHandler(void)
{

	if(get_gps(&gps_data_get) == GSM_ERROR)
	{
		GpsErrorCnt++;
		if(GpsErrorCnt > 250)
		{
		   GpsErrorCnt = 0;
	       set_gps();
	       vTaskDelay(pdMS_TO_TICKS(1000));
		}
	}

}

/**
 * @brief device periodic error handler
 */
static void device_error_handler(void)
{
    /* Periodic call to GSM Error handler */
    GSM_Error_Handler();
}


/**
 * @brief Create Vehicle Health JSON String
 * @return char* JSON String
 */
char *create_can_data_JSON_string(const char *header, const char *fotter)
{
   // char tmp[50];
    /* make empty string */
    appl_runtime_data.JSON_Str[0] = '\0';
    memset(appl_runtime_data.JSON_Str,0,3072);

    /* check if herder present */
    if (header != NULL)
    {
        strcat(appl_runtime_data.JSON_Str, header);
    }

	  ADD_STRING("imei", appl_runtime_data.JSON_Str, get_imei_string())
	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("location", appl_runtime_data.JSON_Str, GetGps()))
	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("BS", appl_runtime_data.JSON_Str, batt_status_str[IsMainBattPlugged()]))

	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("18530902", appl_runtime_data.JSON_Str, Hex18530902data()))
	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("18430203", appl_runtime_data.JSON_Str, Hex18430203data()))

	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("D0", appl_runtime_data.JSON_Str, HexD0data()))
	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("D1", appl_runtime_data.JSON_Str, HexD1data()))
	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("D2", appl_runtime_data.JSON_Str, HexD2data()))
	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("D3", appl_runtime_data.JSON_Str, HexD3data()))
	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("D4", appl_runtime_data.JSON_Str, HexD4data()))
	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("D5", appl_runtime_data.JSON_Str, HexD5data()))
	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("D6", appl_runtime_data.JSON_Str, HexD6data()))
	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("D7", appl_runtime_data.JSON_Str, HexD7data()))
	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("D8", appl_runtime_data.JSON_Str, HexD8data()))
	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("D9", appl_runtime_data.JSON_Str, HexD9data()))
	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("DA", appl_runtime_data.JSON_Str, HexDAdata()))
	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("DB", appl_runtime_data.JSON_Str, HexDBdata()))
	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("DC", appl_runtime_data.JSON_Str, HexDCdata()))
	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("DD", appl_runtime_data.JSON_Str, HexDDdata()))
	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("DE", appl_runtime_data.JSON_Str, HexDEdata()))
	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("E0", appl_runtime_data.JSON_Str, HexE0data()))
	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("E1", appl_runtime_data.JSON_Str, HexE1data()))
	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("E3", appl_runtime_data.JSON_Str, HexE3data()))
	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("E4", appl_runtime_data.JSON_Str, HexE4data()))
	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("14520905", appl_runtime_data.JSON_Str, Hex14520905data()))
	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("ser_bms_imb_status", appl_runtime_data.JSON_Str,imb_status_str[GetImbStatus()]))
	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("ser_mctrl_imb_status", appl_runtime_data.JSON_Str,imb_status_str[GetCtrlImbstatus()]))
      if((GetVehicleImbstatus() & 0x01) == 0x01)
      {
    	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("mctrl_imb_status", appl_runtime_data.JSON_Str,"Immobilized"))
      }
      else
      {
    	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("mctrl_imb_status", appl_runtime_data.JSON_Str,"Mobilized"))
      }
	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("fw_version", appl_runtime_data.JSON_Str, GetDeviceFwVersion()))
	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("vehicle_last_updated_at", appl_runtime_data.JSON_Str, appl_runtime_data.LastUpdatedTime))
	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("location_last_updated_at", appl_runtime_data.JSON_Str, GetGpsLastUpdatedTime()))
	  ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("server_recv_event_timestamp", appl_runtime_data.JSON_Str, get_time_string()))

	  /* Reset All can data Strings */
	   SetCanStringEmpty();
	   MctrlImb_ack = 0;

          /* check if herder present */
    if (fotter != NULL)
    {
        strcat(appl_runtime_data.JSON_Str, fotter);
    }

    return appl_runtime_data.JSON_Str;
}


int GetImbStatus(void)
{
  return imb;
}

int GetCtrlImbstatus(void)
{
	return CtrlImb;
}

int GetImbFlashStatus(void)
{
	return imb_flash_status;
}

