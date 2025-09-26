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
#include "bounce.h"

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

/******************************************************************************
 * Global variables
 *****************************************************************************/

dev_appl_rutime_info appl_runtime_data;

extern IWDG_HandleTypeDef hiwdg;
extern Gsm_Runtime_info gsm_run_info;
extern gps_DataTypeDef gps_data_get;
extern BmsDataString BmsData;
extern uint8_t post_scheduler;
extern uint8_t Imb_ack;

/******************************************************************************
 * Local variables
 *****************************************************************************/

const char content_type[] = "application/vnd.kafka.json.v2+json\"";
uint8_t PostErrCount = 0,GpsErrorCnt = 0;
uint8_t PostScheduler = 30;
uint8_t imb = 0;
uint8_t dev_just_off = 1;


const char imb_status_str[3][15] = {
    "False",
    "True",
    "Not Registered",
};
/******************************************************************************
 * LOCAL FUNCTION PROTOTYPES
 *****************************************************************************/

static void device_can_task(void *args);
static void GpsHandler(void);
static void device_error_handler(void);
char *create_can_data_JSON_string(const char *header, const char *fotter);
char *create_electric_vehicle_JSON_string(const char *header, const char *fotter);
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
        if((post_scheduler > PostScheduler) || (dev_just_off == 1))
		{
			if(Send_httpGet(appl_runtime_data.GetRqData,gsm_run_info.imei) == GSM_OK)
			{
			    if((strstr((char *)&appl_runtime_data.GetRqData, "True")) || strstr((char *)&appl_runtime_data.GetRqData, "true"))
				{
					imb = 1;
				}
				else if((strstr((char *)&appl_runtime_data.GetRqData, "false")) || (strstr((char *)&appl_runtime_data.GetRqData, "False")))
				{
					imb = 0;
				}
				else
				{
					imb = 0;
				}
			}
			else
			{
				imb=2;
			}

			if (Send_httpPost(create_can_data_JSON_string("{","}")) != GSM_OK)
			{
				post_scheduler=0;
			}
			else
			{
				post_scheduler=0;
			    dev_just_off = 0;
			    strcpy(appl_runtime_data.LastUpdatedTime ,get_time_string());
			}

		    vTaskDelay(pdMS_TO_TICKS(1000));

		    run_device_ota();
		    vTaskDelay(pdMS_TO_TICKS(100));

		    Send_httpPost_fleet("/topics/electric_vehicle_telemetry",content_type,create_electric_vehicle_JSON_string("{\"records\":[{\"value\":{", "}}]}"));
		    vTaskDelay(pdMS_TO_TICKS(1000));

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

   initialise_kientetic_Bms();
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
          ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("000000A3", appl_runtime_data.JSON_Str, HexA3data()))
          ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("10281050", appl_runtime_data.JSON_Str, Hex10281050data()))
          ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("1038FF50", appl_runtime_data.JSON_Str, Hex1038FF50data()))
          ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("104E1050", appl_runtime_data.JSON_Str, Hex104E1050data()))
          ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("104FFF50", appl_runtime_data.JSON_Str, Hex104FFF50data()))
          ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("14234050", appl_runtime_data.JSON_Str, Hex14234050data()))
          ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("14244050", appl_runtime_data.JSON_Str, Hex14244050data()))
          ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("14498250", appl_runtime_data.JSON_Str, Hex14498250data()))
          ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("18265040", appl_runtime_data.JSON_Str, Hex18265040data()))
          ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("18275040", appl_runtime_data.JSON_Str, Hex18275040data()))
          ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("18305040", appl_runtime_data.JSON_Str, Hex18305040data()))
          ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("184A5010", appl_runtime_data.JSON_Str, Hex184A5010data()))

          ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("18511040", appl_runtime_data.JSON_Str, Hex18511040data()))

	      ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("server_imb_status", appl_runtime_data.JSON_Str,imb_status_str[GetImbStatus()]))

//		  if((imb == 1)&&(GetBmsImbStatus() == 0xA0))
//		  {
//		      ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("mcu_imb_status", appl_runtime_data.JSON_Str,"IMB on Hold ,Speed > 3kmph"))
//		  }
//		  else if((imb == 1)&&(GetBmsImbStatus() == 0x05))
//		  {
//		      ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("mcu_imb_status", appl_runtime_data.JSON_Str,"TRUE"))
//		  }
//		  else if (GetBmsImbStatus() == 0x00)
//		  {
//		      ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("mcu_imb_status", appl_runtime_data.JSON_Str,"Vehicle not responding"))
//		  }
//		  else
//		  {
//		      ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("mcu_imb_status", appl_runtime_data.JSON_Str,"FALSE"))
//		  }

          ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("fw_version", appl_runtime_data.JSON_Str, GetDeviceFwVersion()))
          ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("vehicle_last_updated_at", appl_runtime_data.JSON_Str, appl_runtime_data.LastUpdatedTime))
          ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("location_last_updated_at", appl_runtime_data.JSON_Str, GetGpsLastUpdatedTime()))
          ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("server_recv_event_timestamp", appl_runtime_data.JSON_Str, get_time_string()))

          /* Reset All can data Strings */
		   SetCanStringEmpty();
           Imb_ack = 0;

          /* check if herder present */
    if (fotter != NULL)
    {
        strcat(appl_runtime_data.JSON_Str, fotter);
    }

    return appl_runtime_data.JSON_Str;
}


/**
 * @brief Create Vehicle Health JSON String
 * @return char* JSON String
 */
char *create_electric_vehicle_JSON_string(const char *header, const char *fotter)
{
    char tmp[50];
    /* make empty string */
    appl_runtime_data.JSON_Str[0] = '\0';
    memset(appl_runtime_data.JSON_Str,0,3072);

    /* check if herder present */
    if (header != NULL)
    {
        strcat(appl_runtime_data.JSON_Str, header);
    }

          ADD_STRING("UID", appl_runtime_data.JSON_Str, get_imei_string())
          ADD_MORE(appl_runtime_data.JSON_Str, ADD_JSON_ELEMENT_FLOAT("BV", appl_runtime_data.JSON_Str,GetBvValue()))
          ADD_MORE(appl_runtime_data.JSON_Str, ADD_JSON_ELEMENT_FLOAT("AMP", appl_runtime_data.JSON_Str,GetAmpValue()))
          ADD_MORE(appl_runtime_data.JSON_Str, ADD_JSON_ELEMENT_FLOAT("RPM", appl_runtime_data.JSON_Str,GetRPMValue()))

		  strcat(appl_runtime_data.JSON_Str,",\"cell_str\":");
		  strcat(appl_runtime_data.JSON_Str,GetCellStrings());

          ADD_MORE(appl_runtime_data.JSON_Str, ADD_JSON_ELEMENT_U8("SOC", appl_runtime_data.JSON_Str,GetSocValue()))
          ADD_MORE(appl_runtime_data.JSON_Str, ADD_JSON_ELEMENT_U8("SOH", appl_runtime_data.JSON_Str,GetSoHValue()))
          ADD_MORE(appl_runtime_data.JSON_Str, ADD_JSON_ELEMENT_U8("MTB", appl_runtime_data.JSON_Str,GetMaxTemprValue()))
          ADD_MORE(appl_runtime_data.JSON_Str, ADD_JSON_ELEMENT_U8("LTB", appl_runtime_data.JSON_Str,GetLowTemprValue()))
          ADD_MORE(appl_runtime_data.JSON_Str, ADD_JSON_ELEMENT_FLOAT("MCV", appl_runtime_data.JSON_Str,GetMaxCellVolt()))
          ADD_MORE(appl_runtime_data.JSON_Str, ADD_JSON_ELEMENT_FLOAT("LCV", appl_runtime_data.JSON_Str,GetMinCellVolt()))
          ADD_MORE(appl_runtime_data.JSON_Str, ADD_JSON_ELEMENT_FLOAT("ODO", appl_runtime_data.JSON_Str,GetOdoValue()))
          ADD_MORE(appl_runtime_data.JSON_Str, ADD_JSON_ELEMENT_U8("VS", appl_runtime_data.JSON_Str,GetVehicleStatus()))
          ADD_MORE(appl_runtime_data.JSON_Str, ADD_JSON_ELEMENT_U8("Range", appl_runtime_data.JSON_Str,GetVehicleRange()))
          ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("TIME", appl_runtime_data.JSON_Str,get_time_string()))
          ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("bFC", appl_runtime_data.JSON_Str, (char*)GetBmsFalutStatus()))
          ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("mFC", appl_runtime_data.JSON_Str, (char*)GetCtrlFalutStatus()))
          //ADD_MORE(appl_runtime_data.JSON_Str, ADD_STRING("cell_str", appl_runtime_data.JSON_Str, GetCellStrings()))

          /* Reset All can data Strings */
		  reset_application_parameter_list();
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


