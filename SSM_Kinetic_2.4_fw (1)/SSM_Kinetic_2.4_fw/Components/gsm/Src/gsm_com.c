/*
 * gsm_com.c
 *
 *  Created on: Nov 18th, 2023
 *      Author: Das, Somen
 *
 * @brief: Handle GSM module communication through AT command sets
 */
#include "gsm_com.h"
#include "storage.h"
#include "app_ota.h"
#include "imu_interface.h"
#include "system_logging.h"
#include "stm32g0xx_ll_gpio.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include"math.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* Debug tag */
#define TAG "GSM "

/* Helper Macro */
#define GSM_CHECK_ERR(x)               \
    if (x != GSM_OK)                   \
    {                                  \
        print_logln("[GSM] [%s]", #x); \
        return GSM_ERROR;              \
    }
#define GSM_CHECK_ERR_RET(x, y)        \
    if (x != GSM_OK)                   \
    {                                  \
        print_logln("[GSM] [%s]", #x); \
        return y;                      \
    }
#define GSM_CHECK_OK(x) \
    if (x == GSM_OK)    \
    {                   \
        return GSM_OK;  \
    }

#define _SEC(x) ((x) * 1000)

/******************************************************************************
 * Type Defs
 *****************************************************************************/

/******************************************************************************
 * Global variables
 *****************************************************************************/
extern RTC_HandleTypeDef hrtc;
extern RTC_TimeTypeDef sTime;
extern RTC_DateTypeDef sDate;
extern HAL_StatusTypeDef ret_rtc;
/******************************************************************************
 * Local variablses
 *****************************************************************************/
uint8_t date[10];
uint8_t time[10];
uint8_t gps_data[18];
uint8_t rst_count = 0;
uint16_t buff_len = 0;
uint16_t year; uint8_t month;
uint8_t days;
uint8_t hours;
uint8_t mins;
uint8_t secs;

char GPS_Buff[20];
char lat_buff[9];
char lon_buff[9];
char GpsLastUpdatedTime[20];

/* GSM runtime data */
Gsm_Runtime_info gsm_run_info;
imb_Runtime_info imb_run_info;
relay_Runtime_info relay_info;
Time_DataTypeDef clock_data_get;
gps_DataTypeDef gps_data_get;

/* GSM Device error cnt */
static uint8_t Error_cnt = 0;
extern uint8_t sleep_mode;


static SemaphoreHandle_t gsm_driver_sem = NULL;

uint64_t g_downloaded_bytes = 0;

/******************************************************************************
 * Local Function Prototypes
 *****************************************************************************/

/**
 * @brief update the DEV IMEI No
 */
static int update_imei_no(void);

/**
 * @brief update the DEV SIM No
 */
//static int update_SIM_no(void);

/**
 * @brief update the DEV SIM No
 */
//static int update_SIM_Provider_Name(void);

/**
 * @brief Get the Network Registration status of SIM
 */
static NetworkRegistrationState getNetworkRegistration(void);

/**
 * @brief Wait for Network registration on SIM
 * @return GSM_OK on Registered || Roaming
 */
static int wait_for_network_registration(uint32_t timeout);

/**
 * @brief check if the GSM module is online, if not
 * perform a power cycle
 */
static int check_GSM_Module_power_state(void);

static int GSM_Check_Multi_Line_Reply(const char *command, const char *reply, uint16_t timeout);
static int GSM_Wait_For_Reply(const char *command, const char *reply, uint16_t timeout);
static int GSM_Wait_For_Lines(const char *command, uint16_t lines, uint16_t timeout);
static int GSM_read_Reply(const char *reply, uint16_t timeout);
static int GSM_read_Lines(uint16_t lines, uint16_t timeout);
static int GSM_handle_file_download(const char *StorageFileName, int FileSize);
static int GSM_read_bytes(uint16_t numBytes, uint16_t timeout);
int checkSimDetection(void);
uint16_t check_for_serially_valid_frames(uint8_t* data, uint16_t len);
/******************************************************************************
 * Global Function Definations
 *****************************************************************************/

/**
 * @brief initalize sim module
 * @param init_timeout wait till initiaze
 */
int init_gsm_module(void)
{
    /* Set no error */
    Error_cnt = 0;

    /* check if semaphore has been created already */
    if (gsm_driver_sem == NULL)
    {
        /* create semaphore */
        gsm_driver_sem = xSemaphoreCreateBinary();
    }

    xSemaphoreGive(gsm_driver_sem);

    init_uart();

    /* Power cycle for GSM Module */
    check_GSM_Module_power_state();

    /* Stop echo commands from GSM */
    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("ATE0", "OK", _SEC(1)))

    /* get the IMEI no */
    update_imei_no();


    while (wait_for_network_registration(_SEC(60)) != GSM_OK)
    {
        /* wait for 10sec and retry network registration */

        vTaskDelay(pdMS_TO_TICKS(_SEC(10)));
   	    break;
    }

    /* SET GPS */
    set_gps();

    /* get time and date */
    get_time_n_date(&clock_data_get);

    //GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+CGACT=1,1", "OK", _SEC(3)))

    return GSM_OK;
}

/*
 * @brief get_imei_string
 */
char *get_imei_string(void)
{
    if (gsm_run_info.imei[0] != 0)
    {
        return &gsm_run_info.imei[0];
    }
    return NULL;
}

/*
 * @brief get_imei_string
 */
const char *get_time_string(void)
{
    if (gsm_run_info.utcString[0] != 0)
    {
        return &gsm_run_info.utcString[0];
    }
    return NULL;
}

/*
 * @brief get_SIM_No_string
 */
const char *get_SIM_No_string(void)
{
    if (gsm_run_info.__SimNo_[0] != 0)
    {
        return &gsm_run_info.__SimNo_[0];
    }
    return NULL;
}

/*
 * @brief get_SIM_No_string
 */
const char *get_SIM_Provider_string(void)
{
    if (gsm_run_info.Provider[0] != 0)
    {
        return &gsm_run_info.Provider[0];
    }
    return NULL;
}

/*
 * @brief get_time_n_date
 */
int get_time_n_date(Time_DataTypeDef *clock_data_get)
{

    if ((GSM_Wait_For_Reply("AT+QLTS=1", "+QLTS: \"20", 300)) == GSM_OK)
    {
        strcpy(gsm_run_info.time_buff, gsm_run_info.ATRsp);
        parser_date(10, gsm_run_info.time_buff, date);
        clock_data_get->year = atoi((char *)&date);
        memset(date, 0, 10);
        parser_date(13, gsm_run_info.time_buff, date);
        clock_data_get->month = atoi((char *)&date);
        memset(date, 0, 10);
        parser_date(16, gsm_run_info.time_buff, date);
        clock_data_get->date = atoi((char *)&date);
        memset(date, 0, 10);

        parser_time(19, gsm_run_info.time_buff, time);
        clock_data_get->hour = atoi((char *)&time);
        memset(time, 0, 10);
        parser_time(22, gsm_run_info.time_buff, time);
        clock_data_get->min = atoi((char *)&time);
        memset(time, 0, 10);
        parser_time(25, gsm_run_info.time_buff, time);
        clock_data_get->sec = atoi((char *)&time);
        memset(time, 0, 10);
        return GSM_OK;
    }
    return GSM_ERROR;
}

void set_clock_in_rtc(void)
{
    sTime.Hours = clock_data_get.hour;
    sTime.Minutes = clock_data_get.min;
    sTime.Seconds = clock_data_get.sec;

    sDate.Date = clock_data_get.date;
    sDate.Month = clock_data_get.month;
    sDate.Year = clock_data_get.year;
    HAL_RTC_SetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
    HAL_RTC_SetDate(&hrtc, &sDate, RTC_FORMAT_BIN);
}

/**
 * @brief GSM Module flush unread data
 */
void GSM_flush(void)
{
    uart_data_flush();
}

/**
 * @brief Send_httpPost
 */
int Send_httpPost(char *postjsonData)
{
    const char host[] = "https://iot.api.alt-mobility.com/device-webhook/";
	const char resource[] = "AT+QHTTPCFG=\"header\",\"Content-type:application/json\"";
	const char auth_key[]="AT+QHTTPCFG=\"header\",\"Authorization: Basic TGxIMTdEMkxscjpzNjJOZEltbkVQYWtSdnVYc0NaSERsSXVLSXY3Rm1BMA==\"";
	//const char testheader[]="AT+QHTTPCFG=\"header\",\"test12: 0000000000000tbkVQYWtSdnVYc0NaSERsSXVLSXY3098754398\"";

	char url[150];

    // print_logln(TAG "HTTP POST REQUEST START");

    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QHTTPSTOP", "OK", 1000))

    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QHTTPCFG=\"requestheader\",0", "OK", 1000))
	char addHeader[100];
    memset(addHeader, 0, 100);
    strcpy(addHeader, resource);

    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply(addHeader, "OK", 1000))
    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply(auth_key , "OK", 2000))
	//GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply(testheader , "OK", 2000))
    memset(url, 0, 150);

    strcpy(url, host);
    memset(gsm_run_info._buffer, 0, 1500);
    sprintf(gsm_run_info._buffer, "AT+QHTTPURL=%i,60", strlen(url));
    if(check_network_status()>8)
    {
       GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply(gsm_run_info._buffer, "CONNECT", 8000))
    }
    else
    {
      return GSM_ERROR;
    }

    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply(url, "OK", 2000))

    memset(gsm_run_info._httpHeader, 0,3072);
    strcpy(gsm_run_info._httpHeader, postjsonData);
    memset(gsm_run_info._reqBuffer, 0,1500);
    sprintf(gsm_run_info._reqBuffer, "AT+QHTTPPOST=%i,60,60", strlen(gsm_run_info._httpHeader));
    if(check_network_status()>8)
    {
      GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply(gsm_run_info._reqBuffer, "CONNECT", 10000))
    }
    else
    {
       return GSM_ERROR;
    }
    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply(gsm_run_info._httpHeader, "+QHTTPPOST: 0,20", 10000))

    // SERVER response read function needed to be defines
    // print_logln(TAG "HTTP POST REQUEST END");

    return GSM_OK;
 }



int Send_httpGet(char *fileName ,char *imei)//const char *path, char *fileName ,char *imei)
{

    const char host[] = "https://fleetos.alt-mobility.com/api/v2/vehicle-immobilization-status/";
	const char auth_key[]="AT+QHTTPCFG=\"header\",\"Api-Key: 7a1f3e24c7b8f0a921dcba05f89d62a4\"";
    char url[100];

    // print_logln(TAG "HTTP GET REQUEST START");

    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QIDEACT=1", "OK", 1000))
    // GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+CGACT=1", "OK", 1000))
    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QHTTPCFG=\"contextid\",1", "OK", 2000))
    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QHTTPCFG=\"requestheader\",0", "OK", 2000))
    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QHTTPCFG=\"responseheader\",0", "OK", 2000))
    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply(auth_key, "OK", 1000))
    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QIACT=1", "OK", 1000))
    memset(url, 0, 100);
    strcpy(url, host);
   // strcat(url, path);
     strcat(url, imei);

     memset(fileName,0,110);

    sprintf(gsm_run_info._buffer, "AT+QHTTPURL=%i,30", strlen(url));

    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply(gsm_run_info._buffer, "CONNECT", 10000))
    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply(url, "OK", 2000))
    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QHTTPGET=80", "+QHTTPGET: 0,200", 10000))


    if (GSM_Wait_For_Lines("AT+QHTTPREAD=80", 2, 100) == GSM_OK)
    {
        strcpy(fileName, gsm_run_info.ATRsp);
    }


    return GSM_OK;
}


int Send_httpPost_fleet(const char *resource, const char *content_type, char *postjsonData)
{
    const char host[] = "https://kafka.fleet.sixsensemobility.com";
    char url[100];
    // print_logln(TAG "HTTP POST REQUEST START");

    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QHTTPSTOP", "OK", 1000))

    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QHTTPCFG=\"requestheader\",0", "OK", 1000))

    //    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QHTTPCFG=\"header\",\"Content-type:", "OK", 2000))

    //    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QHTTPCFG=\"requestheader\",1", "OK", 2000))
    //
    //    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QHTTPCFG=\"requestheader\",1", "OK", 2000))

    char addHeader[100];

    memset(addHeader, 0, 100);
    strcpy(addHeader, "AT+QHTTPCFG=\"header\",\"Content-type:");
    strcat(addHeader, content_type);

    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply(addHeader, "OK", 1000))
    memset(url, 0, 100);

    strcpy(url, host);
    strcat(url, resource);
    memset(gsm_run_info._buffer, 0, 1500);
    sprintf(gsm_run_info._buffer, "AT+QHTTPURL=%i,60", strlen(url));
    if(check_network_status()>8)
    {
       GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply(gsm_run_info._buffer, "CONNECT", 8000))
    }
    else
    {
      return GSM_ERROR;
    }

    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply(url, "OK", 2000))

    memset(gsm_run_info._httpHeader, 0,1024);
    strcpy(gsm_run_info._httpHeader, postjsonData);
    memset(gsm_run_info._reqBuffer, 0,1500);
    sprintf(gsm_run_info._reqBuffer, "AT+QHTTPPOST=%i,60,60", strlen(gsm_run_info._httpHeader));
    if(check_network_status()>8)
    {
      GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply(gsm_run_info._reqBuffer, "CONNECT", 10000))
    }
    else
    {
       return GSM_ERROR;
    }
    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply(gsm_run_info._httpHeader, "+QHTTPPOST: 0,20", 10000))

    // SERVER response read function needed to be defines
    // print_logln(TAG "HTTP POST REQUEST END");

    return GSM_OK;
}


int ParseImbCondition(void)
{
    if (strstr((char *)&gsm_run_info._readBuffer, "false"))
    {
        // strcpy(imb_status,"")
        imb_run_info.__parking = 0;
        imb_run_info.__locked = 0;

        return IMB_FALSE;
    }

    if (strstr((char *)&gsm_run_info._readBuffer, "true"))
    {
        if (strstr((char *)&gsm_run_info._readBuffer, "PARKING"))
        {
            imb_run_info.__parking = 1;
            imb_run_info.__locked = 0;
        }
        else if (strstr((char *)&gsm_run_info._readBuffer, "IMMOBILIZATION"))
        {
            imb_run_info.__parking = 0;
            imb_run_info.__locked = 1;
        }
        return IMB_TRUE;
    }
    return IMB_FALSE;
}

/**
 * @brief GSM Module Error Handler
 */
void GSM_Error_Handler(void)
{
    if (Error_cnt > ERROR_THRESHOLD)
    {
        print_logln("SIM MODULE NOT RESPONDING TRYING TO RESET");
        if (gsm_driver_sem != NULL)
        {
            if (xSemaphoreTake(gsm_driver_sem, (TickType_t)_SEC(20)) != pdTRUE)
            {
                return;
            }

            /* re init gsm module to be safe side */
            init_gsm_module();
        }

    }

    if(checkSimDetection() == NOT_READY)
    {
    	if (gsm_driver_sem != NULL)
		{
			if (xSemaphoreTake(gsm_driver_sem, (TickType_t)_SEC(20)) != pdTRUE)
			{
				return;
			}

			/* re init gsm module to be safe side */
			HAL_GPIO_WritePin(GPIOD, GPIO_PIN_0, GPIO_PIN_SET);
			vTaskDelay(1000);
			HAL_GPIO_WritePin(GPIOD, GPIO_PIN_0, GPIO_PIN_RESET);
		    vTaskDelay(1000);

			init_gsm_module();
		}
    }
}

/******************************************************************************
 * Local Function Definations
 *****************************************************************************/

/**
 * @brief check if the GSM module is online, if not
 * perform a power cycle
 */
static int check_GSM_Module_power_state(void)
{
    if (GSM_Check_Multi_Line_Reply("AT", "OK", _SEC(2)) == GSM_OK)
    {
        //GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT&F", "OK", _SEC(2)))
    	GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+CFUN=0", "OK", _SEC(5)))
    	//GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+CGDCONT=1,\"IPV4V6\",\"quectel.tn.std\"", "OK", _SEC(1)))
    	GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+CGDCONT=1,\"IPV4V6\",\"IOT.com\"", "OK", _SEC(1)))
        GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+CFUN=1", "OK", _SEC(5)))
        GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+CGACT=1,1", "OK", _SEC(5)))
	    return GSM_OK;
    }


    /* Let's do a power cycle */

      HAL_GPIO_WritePin(GPIOD, GPIO_PIN_0, GPIO_PIN_SET);
      vTaskDelay(1000);
      HAL_GPIO_WritePin(GPIOD, GPIO_PIN_0, GPIO_PIN_RESET);
      vTaskDelay(1000);

      HAL_GPIO_WritePin(GPIOA, GPIO_PIN_15, GPIO_PIN_SET);
      vTaskDelay(1000);
      HAL_GPIO_WritePin(GPIOA, GPIO_PIN_15, GPIO_PIN_RESET);
      vTaskDelay(1000);




    /*Lets try again */
    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT", "OK", _SEC(2)))

      //GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT&F", "OK", _SEC(2)))
    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+CFUN=0", "OK", _SEC(5)))
	GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+CGDCONT=1,\"IPV4V6\",\"IOT.com\"", "OK", _SEC(1)))
	//GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+CGDCONT=1,\"IPV4V6\",\"quectel.tn.std\"", "OK", _SEC(1)))
    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+CFUN=1", "OK", _SEC(5)))
    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+CGACT=1,1", "OK", _SEC(5)))
    return GSM_OK;
}

/**
 * @brief Wait for Network registration on SIM
 * @return GSM_OK on Registered || Roaming
 */
static int wait_for_network_registration(uint32_t timeout)
{
    // print_logln("Waiting for network registration - ");
    NetworkRegistrationState state;
    while (timeout > 0)
    {
        state = getNetworkRegistration();
        switch (state)
        {
        case NotRegistered:
            // print_logln("Not registered");
            break;
        case Registered:
            // print_logln("Registered");
            break;
        case Searching:
            // print_logln("Searching");
            break;
        case Denied:
            // print_logln("Denied");
            break;
        case Unknown:
            // print_logln("Unknown");
            break;
        case Roaming:
            // print_logln("Roaming");
            break;
        }
        vTaskDelay(pdMS_TO_TICKS(500));
        timeout -= 500;

        if (state == Registered ||
            state == Roaming)
        {
            return GSM_OK;
        }

        if( Error_cnt > ERROR_THRESHOLD)
		{
		   break;
		}

    }
    return GSM_ERROR;
}

/**
 * @brief Get the Network Registration status of SIM
 */
static NetworkRegistrationState getNetworkRegistration(void)
{
    if (GSM_Wait_For_Lines("AT+CREG?", 3, 1000) == GSM_OK)
    {
        const char delimiter[] = ",";
        char *token = strtok(gsm_run_info.ATRsp, delimiter);
        if (token)
        {
            token = strtok(NULL, delimiter);
            if (token)
            {
                return (NetworkRegistrationState)(token[0] - 0x30);
            }
        }
    }
    return Unknown;
}

/**
 * @brief Send Command and Check for Multiline Response
 */
static int GSM_Check_Multi_Line_Reply(const char *command, const char *reply, uint16_t timeout)
{
    GSM_CHECK_OK(GSM_Wait_For_Reply(command, reply, timeout))
    return GSM_ERROR;
}

static int GSM_Wait_For_Reply(const char *command, const char *reply, uint16_t timeout)
{
    GSM_flush();
    uart_send_frame(command);
    return GSM_read_Reply(reply, timeout);
}

static int GSM_Wait_For_Lines(const char *command, uint16_t lines, uint16_t timeout)
{
    GSM_flush();
    uart_send_frame(command);
    return GSM_read_Lines(lines, timeout);
}

static int GSM_read_Reply(const char *reply, uint16_t timeout)
{
    uint32_t tmr = 0;
    uint16_t idx = 0;
    char data = 0;
    gsm_run_info.ATRsp[idx] = 0;

    if (gsm_driver_sem != NULL)
    {
        if (xSemaphoreTake(gsm_driver_sem, (TickType_t)_SEC(5)) != pdTRUE)
        {
            return GSM_BUSY;
        }

        StartTimer(tmr, timeout);
        do
        {
            vTaskDelay(pdMS_TO_TICKS(5));
            while (uart_data_available() > 0)
            {
                data = (char)uart_data_read();
                if ((data == '\r') || (data == '\n'))
                {
                    continue;
                }
                gsm_run_info.ATRsp[idx++] = data;
                gsm_run_info.ATRsp[idx] = 0;
            }
        } while (IsTimerRunning(tmr) && (strstr(gsm_run_info.ATRsp, reply) == NULL));

        /* No data received from GSM Module */
        if (idx == 0)
        {
            Error_cnt++;
        }

        xSemaphoreGive(gsm_driver_sem);
        return ((IsTimerRunning(tmr) == 1) ? GSM_OK : GSM_ERROR);
    }
    return GSM_ERROR;
}

static int GSM_read_Lines(uint16_t lines, uint16_t timeout)
{
    uint32_t tmr = 0;
    uint16_t idx = 0;
    uint16_t linesFound = 0;
    char data = 0;
    gsm_run_info.ATRsp[idx] = 0;

    if (gsm_driver_sem != NULL)
    {
        if (xSemaphoreTake(gsm_driver_sem, (TickType_t)_SEC(5)) != pdTRUE)
        {
            return GSM_BUSY;
        }

        StartTimer(tmr, timeout);
        do
        {
            vTaskDelay(pdMS_TO_TICKS(5));
            while (uart_data_available() > 0)
            {
                data = (char)uart_data_read();
                if ((data == '\r') || (data == (char)0))
                {
                    continue;
                }

                if ((idx == 0) && (data == '\n'))
                {
                    continue;
                }

                if (data == '\n')
                {
                    linesFound++;
                }

                if (linesFound >= lines)
                {
                    break;
                }
                gsm_run_info.ATRsp[idx++] = data;
                gsm_run_info.ATRsp[idx] = 0;
            }
        } while (IsTimerRunning(tmr) && (linesFound < lines));

        /* No data received from GSM Module */
        if (idx == 0)
        {
            Error_cnt++;
        }
        xSemaphoreGive(gsm_driver_sem);
        return ((IsTimerRunning(tmr) == 1) ? GSM_OK : GSM_ERROR);
    }
    return GSM_ERROR;
}

void parser_time(uint8_t start, char time_buffer_in[], uint8_t time_data_out[])
{
    uint8_t index = 0;

    for (int i = start; i <= 35; i++) // 9 is the maximum length of time data
    {
        index = i - start;
        if (time_buffer_in[i] == 0x3A)
        { // character ":"
            break;
        }
        else
        {
            if (!(time_buffer_in[i] == 0x2C))
            { // character ","
                time_data_out[index] = time_buffer_in[i];
            }
            else
            {
                break;
            }
        }
    }
}

void parser_date(uint8_t start, char date_buffer_in[], uint8_t date_data_out[])
{
    uint8_t index = 0;

    for (int i = start; i <= 35; i++)
    { // 9 is the maximum length of date data
        index = i - start;
        if (date_buffer_in[i] == 0x2F)
        { // character "/"
            break;
        }
        else
            date_data_out[index] = date_buffer_in[i];
    }
}

void parser_ble(uint8_t start, char date_buffer_in[], char date_data_out[])
{
    uint8_t index = 0;

    for (int i = start; i <= 35; i++)
    { // 9 is the maximum length of date data
        index = i - start;
        if (date_buffer_in[i] == 0x2C)
        { // character "/"
            break;
        }
        else
            date_data_out[index] = date_buffer_in[i];
    }
}


void parser_gps(uint8_t start, char gps_buffer_in[], uint8_t gps_data_out[])
{
    uint8_t index = 0;

    for (int i = start; i <= 76; i++)
    { // 67 is the maximum length of gps data
        index = i - start;
        if (gps_buffer_in[i] == 0x2C)
        { // character ","
            break;
        }
        else
            gps_data_out[index] = gps_buffer_in[i];
    }
}

float convertToCoordinates(double rawCoordinate)
{
    int degrees = (int)(rawCoordinate / 100);       // Extract the degrees
    double minutes = rawCoordinate - degrees * 100; // Extract the minutes
    return degrees + (minutes / 60);                // Convert to decimal degrees
}

void initRTC(void)
{

  vTaskDelay(100);
  taskENTER_CRITICAL();

    HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN);

      year = sDate.Year + 2000; // RTC date year is stored as offset from 2000
      month = sDate.Month;
      days = sDate.Date;
      hours = sTime.Hours;
      secs = sTime.Seconds;
      mins = sTime.Minutes;
     taskEXIT_CRITICAL();

      if (year >= 2023)
      {
         gsm_run_info.time_set = 1;
      }
      else
      {
    	 /* get time and date */
    	  get_time_n_date(&clock_data_get);

    	 /* set clock in rtc  */
    	  set_clock_in_rtc();
      }
    sprintf(gsm_run_info.utcString, "%04u-%02u-%02uT%02u:%02u:%02u", year, month,days,hours,mins,secs);

}

/**
 * @brief update the DEV IMEI No
 */
static int update_imei_no(void)
{
	char tmp[50];
	//retry:
    if((GSM_Wait_For_Reply("AT+CGSN=1", "+CGSN:", 300)) == GSM_OK)
    {
       memset(tmp , 0 , 50);
       strcpy(tmp, gsm_run_info.ATRsp);
 	   parse_data(tmp, gsm_run_info.imei, 1, "\"");
       return GSM_OK;
    }
  return GSM_ERROR;
}


/**
 * @brief update the GPS lat,long
 */
int set_gps(void)
{
    if (GSM_Check_Multi_Line_Reply("AT+QGPS=1,30,1,0,1", "OK", _SEC(1)) == GSM_OK)
    {
        /* GPS is OFF and replying*/
        return GSM_OK;
    }
    else
    {
        GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QGPSEND", "OK", _SEC(1)))
    }
    /*Lets try again */
    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QGPS=1,30,1,0,1", "OK", _SEC(1)))
    return GSM_OK;
}

/**
 * @brief update the GPS lat,long
 */
int get_gps(gps_DataTypeDef *gps_data_get)
{
	uint8_t gps_len=0;
    memset(gsm_run_info.ATRsp,0,255);
    memset(gsm_run_info._gpsBuffer,0,90);

    if (GSM_Wait_For_Lines("AT+QGPSLOC=1", 1, 500) == GSM_OK)
    {
        strcpy(gsm_run_info._gpsBuffer, gsm_run_info.ATRsp);
	    if((strstr(gsm_run_info._gpsBuffer, "+CME ERROR: 50") != NULL) || (strstr(gsm_run_info._gpsBuffer, "+CMS ERROR: 50") != NULL))
	    {
		  return GSM_ERROR;
	    }
           gps_len=strlen(gsm_run_info._gpsBuffer);
           if(gps_len > 25)
           {
              parser_gps(21, gsm_run_info._gpsBuffer, gps_data);
              gps_data_get->gps_lat = atof((char *)&gps_data);
              gps_data_get->gps_lat = convertToCoordinates(gps_data_get->gps_lat);
              memset(gps_data, 0, 18);

              parser_gps(36, gsm_run_info._gpsBuffer, gps_data);
              gps_data_get->gps_long = atof((char *)&gps_data);
              gps_data_get->gps_long = convertToCoordinates(gps_data_get->gps_long);
              memset(gps_data, 0, 18);

              sprintf(lat_buff,"%f",gps_data_get->gps_lat);
              sprintf(GPS_Buff,lat_buff);
              strcat(GPS_Buff,",");
              sprintf(lon_buff,"%f",gps_data_get->gps_long);
              strcat(GPS_Buff,lon_buff);
              strcpy(GpsLastUpdatedTime,get_time_string());
              return GSM_OK;
           }
       return GSM_OK;
    }
	return GSM_ERROR;
    vTaskDelay(100);
}

int bluetooth_enable(void)
{
    char ble_name[100];
    char tmp[10];

 retry:
    if (GSM_Check_Multi_Line_Reply("AT+QBTPWR=1", "OK", _SEC(2)) == GSM_OK)
    {
        memset(ble_name, 0, 100);
        strcpy(ble_name, "AT+QBTADVDATA=20,\"0201061009");
        ADD_JASON_ELEMENT_HEX(ble_name, gsm_run_info.imei[0]);
        ADD_JASON_ELEMENT_HEX(ble_name, gsm_run_info.imei[1]);
        ADD_JASON_ELEMENT_HEX(ble_name, gsm_run_info.imei[2]);
        ADD_JASON_ELEMENT_HEX(ble_name, gsm_run_info.imei[3]);
        ADD_JASON_ELEMENT_HEX(ble_name, gsm_run_info.imei[4]);
        ADD_JASON_ELEMENT_HEX(ble_name, gsm_run_info.imei[5]);
        ADD_JASON_ELEMENT_HEX(ble_name, gsm_run_info.imei[6]);
        ADD_JASON_ELEMENT_HEX(ble_name, gsm_run_info.imei[7]);
        ADD_JASON_ELEMENT_HEX(ble_name, gsm_run_info.imei[8]);
        ADD_JASON_ELEMENT_HEX(ble_name, gsm_run_info.imei[9]);
        ADD_JASON_ELEMENT_HEX(ble_name, gsm_run_info.imei[10]);
        ADD_JASON_ELEMENT_HEX(ble_name, gsm_run_info.imei[11]);
        ADD_JASON_ELEMENT_HEX(ble_name, gsm_run_info.imei[12]);
        ADD_JASON_ELEMENT_HEX(ble_name, gsm_run_info.imei[13]);
        ADD_JASON_ELEMENT_HEX(ble_name, gsm_run_info.imei[14]);
        strcat(ble_name, "\"");
        GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply(ble_name, "OK", _SEC(1)))
        GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QBTGATSS=0,1,6159,1", "OK", _SEC(1)))
        GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QBTGATSC=0,0,58,1,10777", "OK", _SEC(1)))
        GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QBTGATSCV=0,0,3,1,10777,244,\"1234\"", "OK", _SEC(1)))
        GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QBTGATSCD=0,0,3,1,10498,2,\"0300\"", "OK", _SEC(1)))
        GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QBTGATSS=1,0,\"ea88fb2dc65b9e5badee455f3c7f356b\",1", "OK", _SEC(1)))
        GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QBTGATSC=1,0,58,0,\"997d57c96d18ae91b34af639bab373ca\"", "OK", _SEC(1)))
        GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QBTGATSCV=1,0,3,0,\"997d57c96d18ae91b34af639bab373ca\",20,\"1234\"", "OK", _SEC(1)))
        GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QBTGATSCD=1,0,3,1,10498,2,\"0300\"", "OK", _SEC(1)))
        GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QBTGATSC=1,1,220,0,\"987d57c96d18ae91b34af639bab373ca\"", "OK", _SEC(1)))
        GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QBTGATSCV=1,1,3,0,\"987d57c96d18ae91b34af639bab373ca\",20,\"1234\"", "OK", _SEC(1)))
        GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QBTGATSCD=1,1,3,1,10498,2,\"0300\"", "OK", _SEC(1)))
        GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QBTGATSSC=1,1", "OK", _SEC(1)))
        GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QBTADV=1", "OK", _SEC(1)))
        //GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QBTLERCVM=1,10000", "OK", _SEC(1)))
    }
    else
    {
        /*Lets try again */
    	ble_disable();
        goto retry;
    }

    gsm_run_info.ble_enable = 1;
    return GSM_OK;
}

int ble_disable(void)
{
   GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QBTPWR=0", "OK", _SEC(2)))
   return GSM_ERROR;
}

int check_ble_connection(void)
{
	char ble_str[35];
    memset(gsm_run_info.ble_client,0,120);
    if(GSM_Wait_For_Lines("AT+QBTLESTATE?", 3, 1000) == GSM_OK)
    {
        strcpy(gsm_run_info.ble_client, gsm_run_info.ATRsp);
        if(cle_check_connection_state(gsm_run_info.ble_client,ble_str))
        {
            return GSM_OK;
        }
    }
    return GSM_ERROR;
}

int cle_check_connection_state(char* bleRspBuffer, char* macStrOut)
{
    const char delimiter[] = ",";
    char *token = strtok(bleRspBuffer, delimiter);
    if (token != NULL)
    {
        token = strtok(NULL, delimiter);
        if (token != NULL)
        {
            token = strtok(NULL, delimiter);
            if (token != NULL)
            {
                strcpy(macStrOut, &token[1]);    // MAC address
                token = strtok(NULL, delimiter);
                if (token != NULL)
                {
                    return (token[0] - 0x30); // State 0 | 1
                }
            }
        }
    }
    return 0;
}

int ble_send_TRUE_data(void)
{
    uint8_t S0, S1, S2;
    char tmp[20];
    char ble_data[150];

    memset(ble_data, 0, 150);
    memset(tmp, 0, 20);
    strcpy(ble_data, "AT+QBTGATSNOD=0,0,22,5,\"312C");
    ADD_DEC_TO_TEXT(ble_data, gps_data_get.speed);
    if (GSM_Wait_For_Lines(ble_data, 7, 7000) == GSM_OK)
    {
       strcpy(gsm_run_info.ble_data, gsm_run_info.ATRsp);
       check_relay_status();

       return GSM_OK;
    }

    return GSM_ERROR;
}

int ble_send_FALSE_data(void)
{
    uint8_t S0, S1, S2;
    char tmp[20];
    char ble_data[150];

    memset(ble_data, 0, 150);
    memset(tmp, 0, 20);
    strcpy(ble_data, "AT+QBTGATSNOD=0,0,22,5,\"302C");
    ADD_DEC_TO_TEXT(ble_data, gps_data_get.speed);
    if (GSM_Wait_For_Lines(ble_data,7,7000) == GSM_OK)
    {
        strcpy(gsm_run_info.ble_data, gsm_run_info.ATRsp);
        check_relay_status();
        return GSM_OK;
    }

    return GSM_ERROR;
}

void check_relay_status(void)
{
    if (strstr((char *)&gsm_run_info.ble_data, "66616c7365"))
    {
        relay_info.__R1 = 0;
        relay_info.__R2 = 0;
    }
   if (strstr((char *)&gsm_run_info.ble_data, "74727565"))
    {
        relay_info.__R1 = 1;
        relay_info.__R2 = 1;
    }
    else if (strstr((char *)&gsm_run_info.ble_data, "7231"))
    {
        relay_info.__R1 = 1;
        relay_info.__R2 = 0;
    }
}

int check_network_status(void)
{
	char network_str[20];
	char network_value[2];
	int network_strength=0;

    if (GSM_Wait_For_Lines("AT+CSQ", 1, 100) == GSM_OK)
    {
        strcpy(network_str, gsm_run_info.ATRsp);
        parser_network(6,network_str,network_value);
        network_strength = atoi(network_value);
        return network_strength;
    }
    return network_strength;
}

void parser_network(char start, char net_buffer_in[], char net_data_out[])
{
  uint8_t index=0;

  for(int i = start;i <=10;i++){ //9 is the maximum length of NETWORK data

      index = i - start;
       if(!(net_buffer_in[i]==32))
        {
          if(net_buffer_in[i] == 0x2C)
           { // character ","
      	     break;
           }
          else
        	net_data_out[index] = net_buffer_in[i];
        }

    }
}

int arrayToDecimal(const char *array, int length)
{
    int decimal = 0;
    int base = 1;

    for (int i = length - 1; i >= 0; i--) {
        if (isDigit(array[i])) {
            decimal += (array[i] - '0') * base;
            base *= 10;
        }
    }

    return decimal;
}

bool isDigit(char c) {
    return c >= '0' && c <= '9';
}


int bufferToInt(const char *buffer, int start, int len)
{
    int intValue = 0;
    int multiplier = 1;

    if (start < 0 || len <= 0) {
        printf("Invalid start position or length.\n");
        return 0; // Return an error code as needed
    }

    for (int i = start + len - 1; i >= start; i--) {
        if (buffer[i] < '0' || buffer[i] > '9') {
            printf("Invalid character in the buffer.\n");
            return 0; // Return an error code as needed
        }

        intValue += (buffer[i] - '0') * multiplier;
        multiplier *= 10;
    }

    return intValue;
}

int parse_data(char* inBuffer, char* outBuffer, int pos,const char* delimiter)
{
	char buffer[250];
	memset(buffer,0,250);

	strcpy(buffer,inBuffer);
	char *token = strtok(buffer, delimiter);

	for( int i = 0; i <= pos; i++ )
	{
		if(i==pos)
		{
            strcpy(outBuffer,token);
		}
	 token = strtok(NULL,delimiter);
	}
	return 0;

}

double calculateDistance(double lat1, double lon1, double lat2, double lon2) {
    double R = 6371; // Earth's radius in kilometers
    double dLat = (lat2 - lat1) * (M_PI / 180.0);
    double dLon = (lon2 - lon1) * (M_PI / 180.0);
    double a = sin(dLat / 2) * sin(dLat / 2) + cos(lat1 * M_PI / 180.0) * cos(lat2 * M_PI / 180.0) * sin(dLon / 2) * sin(dLon / 2);
    double c = 2 * atan2(sqrt(a), sqrt(1 - a));
    double distance = R * c;
    return distance;
}
int isInsideGeofence(double lat, double lon, double geofenceCenterLat, double geofenceCenterLon, double geofenceRadius)
{
    double distance = calculateDistance(lat, lon, geofenceCenterLat, geofenceCenterLon);
    if ((distance+0.5) <= geofenceRadius) {
        return 1; // Inside the geofence
    }
    return 0; // Outside the geofence
}
int PowerDown(void)
{
   GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QPOWD=1", "OK", _SEC(1)))
   return GSM_OK;
}

/**
 * @brief Send HTTP GET request through GSM Module
 * @param Url : Full Url of the request
 * @param StorageFileName : File Name
 * @return GSM Status.
 */
int gsm_download_file(const char *Url, const char *StorageFileName)
{
	const char auth_key[]="AT+QHTTPCFG=\"header\",\"Authorization: Basic ZGV2aWNlOlNpeHNlbnNlTW9iaWxpdHkw\"";

    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QIDEACT=1", "OK", 1000))
    // GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+CGACT=1", "OK", 1000))
    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QHTTPCFG=\"contextid\",1", "OK", 2000))
    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QHTTPCFG=\"requestheader\",0", "OK", 2000))
    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QHTTPCFG=\"responseheader\",0", "OK", 2000))
    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply(auth_key, "OK", 1000))

    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QIACT=1", "OK", 1000))
    sprintf(gsm_run_info.ATReq, "AT+QHTTPURL=%i,30", strlen(Url));
    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply(gsm_run_info.ATReq, "CONNECT", 2000))
    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply(Url, "OK", 2000))
    GSM_CHECK_ERR(GSM_Wait_For_Lines("AT+QHTTPGET=80", 3, _SEC(20)))

    return GSM_handle_file_download(StorageFileName, GetFwSize());
}


//static int GSM_handle_file_download(const char *StorageFileName, int FileSize)
//{
//    int retval = 0;
//    int cStream_len = 0;
//    int bytes_downloaded = 0;
//    uint16_t Max_Chunk_len = 4096;
//
//  //  file_create_new_file(StorageFileName);
//    do
//    {
//        //HAL_GPIO_TogglePin(U_LED_GPIO_Port, U_LED_Pin);
//        memset( gsm_run_info.ATReq , 0 , 255 );
//        /* Set the chunk size for download */
//        sprintf(gsm_run_info.ATReq, "AT+QHTTPGETEX=80,%d,%d", bytes_downloaded, Max_Chunk_len);
//
//        print_logln(" %s",gsm_run_info.ATReq);
//
//        /* http read at chunk size */
//        if (GSM_Wait_For_Lines(gsm_run_info.ATReq, 3, _SEC(20)) == GSM_OK)
//        {
//            /* check for http response */
//            if(strstr(gsm_run_info.ATRsp, "+QHTTPGET: 0,206") != NULL)
//            {
//                /* get current http stream length */
//                cStream_len = atoi(&gsm_run_info.ATRsp[21]);
//            }
//            else
//            {
//                print_logln("[GSM ERR] Negetive File Download Response");
//                retval = GSM_NO_RSP;
//            }
//        }
//
//        /* Flush GSM Buffer */
//        vTaskDelay(pdMS_TO_TICKS(200));
//        GSM_flush();
//
//        /* Send GSM command */
//        uart_send_frame("AT+QHTTPREAD=80");
//
//        /* read the stream from GSM */
//        if ((retval = GSM_read_bytes((cStream_len + 10), _SEC(20))) == GSM_OK)
//        {
//            /* Save the chunk to storage */
//            retval = file_write_to_file(StorageFileName, (void*)&gsm_run_info._readBuffer[11], cStream_len);
//
//            /* update downloaded bytes */
//            bytes_downloaded += cStream_len;
//            g_downloaded_bytes += cStream_len;
//        }
//        else
//        {
//            print_logln("[GSM ERR] Stream Read failed rem: %d", (FileSize - bytes_downloaded));
//            retval = GSM_NO_RSP;
//        }
//
//        vTaskDelay(pdMS_TO_TICKS(200));
//        /* something went wrong break*/
//        if(retval != GSM_OK)
//        {
//        	//g_downloaded_bytes = 0;
//            //file_delete_file(StorageFileName);
//        	//w25qxx_chip_erase(&w25qxx);
//           // w25qxx_littlefs_init(&w25qxx);
//           print_logln("[GSM ERR] Failed File Download");
//            break;
//        }
//
//        /* Run till all the bytes are downloaded */
//    } while ((bytes_downloaded < FileSize) && (cStream_len != 0));
//    return retval;
//}


static int GSM_handle_file_download(const char *StorageFileName, int FileSize)
{
    int retval = 0;
    int cStream_len = 0;
    int bytes_downloaded = 0;
    uint16_t bytes = 0;
    uint16_t Max_Chunk_len = 4096;

  //  file_create_new_file(StorageFileName);
    do
    {
        //HAL_GPIO_TogglePin(U_LED_GPIO_Port, U_LED_Pin);
        memset( gsm_run_info.ATReq , 0 , 255 );
        /* Set the chunk size for download */
        sprintf(gsm_run_info.ATReq, "AT+QHTTPGETEX=80,%d,%d", bytes_downloaded, Max_Chunk_len);

        print_logln(" %s",gsm_run_info.ATReq);

        /* http read at chunk size */
        if (GSM_Wait_For_Lines(gsm_run_info.ATReq, 3, _SEC(20)) == GSM_OK)
        {
            /* check for http response */
            if(strstr(gsm_run_info.ATRsp, "+QHTTPGET: 0,206") != NULL)
            {
                /* get current http stream length */
                cStream_len = atoi(&gsm_run_info.ATRsp[21]);
            }
            else
            {
                print_logln("[GSM ERR] Negetive File Download Response");
                retval = GSM_NO_RSP;
            }
        }

        /* Flush GSM Buffer */
        vTaskDelay(pdMS_TO_TICKS(200));
        GSM_flush();

        /* Send GSM command */
        uart_send_frame("AT+QHTTPREAD=80");

        /* read the stream from GSM */
        if ((retval = GSM_read_bytes((cStream_len + 10), _SEC(20))) == GSM_OK)
        {
            /* Save the chunk to storage */
            //retval = file_write_to_file(StorageFileName, (void*)&gsm_run_info._readBuffer[11], cStream_len);
        	bytes = check_for_serially_valid_frames((uint8_t*)&gsm_run_info._readBuffer[11], cStream_len);

        	retval = file_write_to_file(StorageFileName, (void*)&gsm_run_info._readBuffer[11], bytes);

            /* update downloaded bytes */
        	bytes_downloaded += bytes;
            g_downloaded_bytes += bytes;
        }
        else
        {
            print_logln("[GSM ERR] Stream Read failed rem: %d", (FileSize - bytes_downloaded));
            retval = GSM_NO_RSP;
        }

        vTaskDelay(pdMS_TO_TICKS(200));
        /* something went wrong break*/
        if(retval != GSM_OK)
        {
        	//g_downloaded_bytes = 0;
            //file_delete_file(StorageFileName);
        	//w25qxx_chip_erase(&w25qxx);
           // w25qxx_littlefs_init(&w25qxx);
           print_logln("[GSM ERR] Failed File Download");
            break;
        }

        /* Run till all the bytes are downloaded */
    } while ((bytes_downloaded < FileSize) && (cStream_len != 0));
    return retval;
}




uint16_t check_for_serially_valid_frames(uint8_t* data, uint16_t len)
{
    char line[100] = {0};
    uint16_t ota_byte_cnt = 0;
    uint16_t bytes = 0;
    int i = 0;

    while(ota_byte_cnt < len)
    {
        if ((ota_byte_cnt + 1 < len) && (data[ota_byte_cnt] == '\r') && (data[ota_byte_cnt + 1] == '\n'))
        {
            line[i] = '\r';
            line[i + 1] = '\n';
            line[i + 2] = '\0';
            if(ota_byte_cnt == 0)
            {
            	break;
            }
            if(FileSrecVerifyChecksum(line) == OTA_OK)
            {
                i = 0;
                ota_byte_cnt += 2;
                bytes = ota_byte_cnt;
            	if(line[1] == '7')
            	{
            		break;
            	}
            }
            else
            {
            	break;
            }
        }
        else
        {
        	line[i++] = data[ota_byte_cnt];
        	ota_byte_cnt++;
        }
    }

    return bytes;
}


/**
 * @brief Read raw bytes from GSM Module
 * @param numBytes : Number of bytes to be ready
 * @param timeout : GSM Module Read timeout
 * @return GSM Status
*/
static int GSM_read_bytes(uint16_t numBytes, uint16_t timeout)
{
    uint32_t tmr = 0;
    uint16_t idx = 0;

    /* check if initialize properly */
    if (gsm_driver_sem != NULL)
    {
        /* take control of GSM driver */
        if (xSemaphoreTake(gsm_driver_sem, (TickType_t)_SEC(5)) != pdTRUE)
        {
            return GSM_BUSY;
        }

        /* start response wait timer */
        StartTimer(tmr, timeout);
        do
        {
            vTaskDelay(pdMS_TO_TICKS(5));
            while (uart_data_available() > 0)
            {
                gsm_run_info._readBuffer[idx++] = (char)uart_data_read();
            }
        } while (IsTimerRunning(tmr) && (idx < numBytes));

        /* No data received from GSM Module */
        if (idx == 0)
        {
            Error_cnt++;
        }
        xSemaphoreGive(gsm_driver_sem);
        return ((IsTimerRunning(tmr) == 1) ? GSM_OK : GSM_ERROR);
    }
    return GSM_ERROR;
}


int gsm_send_http_get_request(const char *Url, const char *body, char *responseOut)
{
    (void)body;

    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QIDEACT=1", "OK", 1000))
    // GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+CGACT=1", "OK", 1000))
    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QHTTPCFG=\"contextid\",1", "OK", 2000))
    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QHTTPCFG=\"requestheader\",0", "OK", 2000))
    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QHTTPCFG=\"responseheader\",0", "OK", 2000))
    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QIACT=1", "OK", 1000))

    sprintf(gsm_run_info.ATReq, "AT+QHTTPURL=%i,30", strlen(Url));

    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply(gsm_run_info.ATReq, "CONNECT", 2000))
    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply(Url, "OK", 2000))
    GSM_CHECK_ERR(GSM_Check_Multi_Line_Reply("AT+QHTTPGET=80", "+QHTTPGET: 0,200", 5000))

    if (GSM_Wait_For_Lines("AT+QHTTPREAD=80", 2, _SEC(20)) == GSM_OK)
    {
        strcpy(responseOut, &gsm_run_info.ATRsp[9]);
    }

    return GSM_OK;


}

char * GetGps(void)
{
	return GPS_Buff;
}

char * GetGpsLastUpdatedTime(void)
{
	return GpsLastUpdatedTime;
}



int checkSimDetection(void)
{
   if(GSM_Wait_For_Lines("AT+QSIMSTAT?", 1, 300) == GSM_OK)
   {
	  if(strstr(gsm_run_info.ATRsp, "+QSIMSTAT: 0,1"))
	  {
	     return READY;
	  }
	  else if(strstr(gsm_run_info.ATRsp, "+QSIMSTAT: 0,0"))
	  {
	  	 return NOT_READY;
	  }
   }
   return GSM_ERROR;
}

// static void gsm_log_req(const char *cmd)
// {
//     // DEBUG_v("< [%s]", cmd);
// }

// static void gsm_log_rsp(const char *reply)
// {
//     // reply.replace('\r', '-'); reply.replace('\n', '_'); DEBUG_v("> [%s]", reply.c_str());
// }
