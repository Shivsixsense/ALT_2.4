/*
 * quantum.c
 *
 *  Created on: Aug 22, 2024
 *      Author: apple
 */

#include <can_interface.h>
#include"system_types.h"
#include "system_util.h"
#include "string.h"
#include "stdio.h"
#include "gsm_com.h"
#include "dev_appl.h"

#include "../inc/bounce.h"
/******************************************************************************
 * Marco Defs
 *****************************************************************************/

/* Debug Log tag */

#define TAG " Quantum "

#define IMBSPEEDTHRESHOLD  3
/******************************************************************************
 * Type Defs
 *****************************************************************************/

/******************************************************************************
 * Global variables
 *****************************************************************************/

extern IWDG_HandleTypeDef hiwdg;

xQueueHandle CanKienticTxQueue;
static xTaskHandle kienteic_task_h = NULL;
static xTaskHandle quatum_tx_task_h = NULL;
extern uint8_t rx_can_flag ;
/******************************************************************************
 * Local variables
 *****************************************************************************/

BmsDataString BmsData;
EvApplParamList appl_params_list;


uint16_t NoResponseCnt = 0;
uint8_t Imb_ack = 0;
uint8_t Vehicle_speed = 0;
uint8_t just_off = 0;
uint8_t init_ota = 1;

 uint8_t imb_value[3]= {
    0x00,
    0x01,
    0x00,
};

uint8_t imb_true = 0, imb_false = 0;
char Cell_string[255];

/******************************************************************************
 * LOCAL FUNCTION PROTOTYPES
 *****************************************************************************/

static void quantum_receive_message_task(void *args);
static void quantum_tx_pulse_message_task(void *args);
void update_Quantum_application_parameter_list(CAN_User_msg *response);
static uint8_t CalBattVoltageValue(uint8_t *data);
void hexArrayToHexString( unsigned char *hex_array, char *result_str);
static float CalBattAmpValue(uint8_t *data);
static uint8_t CalehicleRangeValue(uint8_t *data);
static float CalOdoValue(uint8_t *data);
static float CalRPMValue(uint8_t *data);
static float CalMinCellVoltValue(uint8_t *data);
static float CalMaxCellVoltValue(uint8_t *data);
/******************************************************************************
 * GLOBAL FUNCTION DEFINITIONS
 *****************************************************************************/



/** Global Fucntion Definations */

int initialise_kientetic_Bms(void)
{

    CanKienticTxQueue = xQueueCreate(CAN_RX_QUEUE_LEN, sizeof(CAN_User_msg));
    /* create isotp rx task to handle rx can frames */
    if (xTaskCreate(quantum_receive_message_task, "Bms_receive_message_task", 1024, NULL, QUANTUM_SERVICE_TASK_PRIORITY, &kienteic_task_h) != pdPASS)
    {
        /* something serious is wrong */
        return 1;
    }
    /* create isotp rx task to handle rx can frames */
	if (xTaskCreate(quantum_tx_pulse_message_task, "Bms_transmitt_message_task", 1024, NULL, QUANTUM_SERVICE_TASK_PRIORITY, &quatum_tx_task_h) != pdPASS)
	{
		/* something serious is wrong */
		return 1;
	}


    /* everything is just fine as it should be */
    return 0;
}

/**
 * @brief Receive response data
 */
static void quantum_receive_message_task(void *args)
{
    /* Holder from isotp rx frame generic to can msg */
	CAN_User_msg rxFrame;

    for (;;)
    {
        /** Wait for ECU response direct from CAN */
        if (xQueueReceive(CanKienticRxQueue, &rxFrame, pdMS_TO_TICKS(portMAX_DELAY)) == pdPASS)
        {
        	update_Quantum_application_parameter_list(&rxFrame);
        	init_ota = 0;
        }
        vTaskDelay(pdMS_TO_TICKS(1));
    }

    /* Unexpected exit happend */
    vTaskDelete(NULL);
}

/**
 * @brief Receive response data
 */
static void quantum_tx_pulse_message_task(void *args)
{
    /* Holder from isotp rx frame generic to can msg */
	CAN_User_msg TxFrame;
    for (;;)
    {
    	rx_can_flag = 2;

    	TxFrame.ExtId = 0xA1;
    	memset(TxFrame.data,0,8);
  	    HAL_IWDG_Refresh(&hiwdg);
  	    TxFrame.data[0] = imb_value[GetImbStatus()];
		rte_send_can_message_to_queue(&TxFrame,1000);
	    vTaskDelay(pdMS_TO_TICKS(100));

    	if(rx_can_flag == 2)
		{
			NoResponseCnt++;
			if(NoResponseCnt > 20)
			{
				 /* Reset All can data Strings */
			     SetCanStringEmpty();

				 Imb_ack = 0;
				 NoResponseCnt = 0;
				 init_ota = 1;
				 Vehicle_speed = 0;
			}
		}

    }

    /* Unexpected exit happend */
    vTaskDelete(NULL);
}

/**
 * @brief Generic CAN send Interface generic
 * @param canFrame : (void*) Generic Can frame interface
 * @param waitTimeout : (U32) time out time
 */
int rte_send_can_message_to_queue(void *canFrame, U32 waitTimeout)
{
	if(xQueueSendToBack(CanKienticTxQueue, canFrame, pdMS_TO_TICKS(waitTimeout)) != pdPASS)
	{
		return HAL_ERROR;
	}
   return HAL_OK;
}


/******************************************************************************
 * LOCAL FUNCTION DEFINITIONS
 *****************************************************************************/



void update_Quantum_application_parameter_list(CAN_User_msg *response)
{

	switch (response->ExtId)
	{
	     case 0XA3:
		 {
			hexArrayToHexString(response->data , BmsData.strA3data);
			break;
		 }


		 case 0x10281050:
		 {
		    hexArrayToHexString(response->data , BmsData.str10281050data);
			appl_params_list.SOC = hexToDecimal(response->data, 1, 0);
			CalehicleRangeValue(response->data);
		    break;
		 }

		  case 0x1038FF50:
		  {
		     hexArrayToHexString(response->data , BmsData.str1038FF50data);
			 hexArrayToHexString(response->data , (char*)appl_params_list.cFC);
		     break;
		  }

		  case 0x104E1050:
		  {
			 hexArrayToHexString(response->data , BmsData.str104E1050data);
			 break;
		  }

		  case 0x104FFF50:
		  {
			 hexArrayToHexString(response->data , BmsData.str104FFF50data);
			 break;
		  }

		  case 0x14234050:
		  {
			 hexArrayToHexString(response->data , BmsData.str14234050data);
			 break;
		  }

		  case 0x14244050:
		  {
			 hexArrayToHexString(response->data , BmsData.str14244050data);
			 CalMinCellVoltValue(response->data);
			 CalMaxCellVoltValue(response->data);
			 break;
		  }

		  case 0x14498250:
		  {
			 hexArrayToHexString(response->data , BmsData.str14498250data);
			 appl_params_list.MTB = hexToDecimal(response->data, 1, 4);
			 appl_params_list.LTB = hexToDecimal(response->data, 1, 5);
			 CalBattVoltageValue(response->data);
			 break;
		  }

		  case 0x18265040:
		  {
			 hexArrayToHexString(response->data , BmsData.str18265040data);
			 CalBattAmpValue(response->data);
			 appl_params_list.VS = hexToDecimal(response->data, 1, 7);
			 appl_params_list.SPD = hexToDecimal(response->data, 1, 6);
			 appl_params_list.cTMP = hexToDecimal(response->data, 1, 0);
			 appl_params_list.mTMP = hexToDecimal(response->data, 1, 1);
			 break;
		  }

		  case 0x18275040:
		  {
			 hexArrayToHexString(response->data , BmsData.str18275040data);
			 CalRPMValue(response->data);
			 break;
		  }

		  case 0x18305040:
		  {
			 hexArrayToHexString(response->data , BmsData.str18305040data);
			 hexArrayToHexString(response->data , (char*)appl_params_list.mFC);
			 break;
		  }


		  case 0x184A5010:
		  {
			 hexArrayToHexString(response->data , BmsData.str184A5010data);
			 CalOdoValue(response->data);
			 break;
		  }
		  case 0x18511040:
		  {
			 hexArrayToHexString(response->data , BmsData.str18511040data);
			 break;
		  }

		  default:
		  {
			 break;
		  }
	}

}

static float CalBattAmpValue(uint8_t *data)
{
    unsigned char tmpr[2];
    memset(tmpr, 0, 2);
    // swapBytesAndStore(Sonalika_Data.Hex18fee500,tmp,0,0);
    swapBytesHexArray(data, 2, 2, tmpr);
    appl_params_list.AMP = hexToDecimal(tmpr, 2, 0);
    appl_params_list.AMP = appl_params_list.AMP * 0.1;
    return appl_params_list.AMP;
}

static float CalRPMValue(uint8_t *data)
{
    unsigned char tmpr[2];
    memset(tmpr, 0, 2);
    // swapBytesAndStore(Sonalika_Data.Hex18fee500,tmp,0,0);
    swapBytesHexArray(data, 0, 1, tmpr);
    appl_params_list.RPM = hexToDecimal(tmpr, 2, 0);
    appl_params_list.RPM = appl_params_list.RPM * 0.1;
    return appl_params_list.RPM;
}



static uint8_t CalBattVoltageValue(uint8_t *data)
{
    unsigned char tmpr[2];
    memset(tmpr, 0, 2);
    swapBytesHexArray(data, 0, 1, tmpr);
    appl_params_list.BV = hexToDecimal(tmpr, 2, 0);
    appl_params_list.BV = appl_params_list.BV * 0.01;
    return appl_params_list.BV;
}

static uint8_t CalehicleRangeValue(uint8_t *data)
{
    unsigned char tmpr[2];
    memset(tmpr, 0, 2);
    // swapBytesAndStore(Sonalika_Data.Hex18fee500,tmp,0,0);
    swapBytesHexArray(data, 1, 2, tmpr);
    appl_params_list.RemRange = hexToDecimal(tmpr, 2, 0);
   // appl_params_list.SOC = appl_params_list.SOC * 0.1;
    return appl_params_list.RemRange;
}


static float CalOdoValue(uint8_t *data)
{
    unsigned char tmpr[4];
    memset(tmpr, 0, 4);
    // swapBytesAndStore(Sonalika_Data.Hex18fee500,tmp,0,0);
    swapBytesHexArray(data, 0, 3, tmpr);
    appl_params_list.ODO = hexToDecimal(tmpr, 4, 0);
    appl_params_list.ODO = appl_params_list.ODO * 0.1;
    return appl_params_list.ODO;
}

static float CalMaxCellVoltValue(uint8_t *data)
{
	unsigned char tmpr[2];
	memset(tmpr, 0, 2);
	// swapBytesAndStore(Sonalika_Data.Hex18fee500,tmp,0,0);
	swapBytesHexArray(data, 6, 7, tmpr);
	appl_params_list.MCV = hexToDecimal(tmpr, 2, 0);
	appl_params_list.MCV = appl_params_list.MCV * 0.001;
	return appl_params_list.MCV;
}

static float CalMinCellVoltValue(uint8_t *data)
{
    unsigned char tmpr[2];
    memset(tmpr, 0, 2);
    // swapBytesAndStore(Sonalika_Data.Hex18fee500,tmp,0,0);
    swapBytesHexArray(data, 2, 3, tmpr);
    appl_params_list.LCV = hexToDecimal(tmpr, 2, 0);
    appl_params_list.LCV = appl_params_list.LCV * 0.001;
    return appl_params_list.LCV;
}




void hexArrayToHexString( unsigned char *hex_array, char *result_str)
{
    for (int i = 0; i < 8; i++) {
        sprintf(result_str + 2 * i, "%02x", hex_array[i]);
    }
}



char *Hex10281050data(void)
{
	return BmsData.str10281050data;
}

char *Hex1038FF50data(void)
{
	return BmsData.str1038FF50data;
}

char *Hex104E1050data(void)
{
	return BmsData.str104E1050data;
}

char *Hex104FFF50data(void)
{
	return BmsData.str104FFF50data;
}

char *Hex14234050data(void)
{
	return BmsData.str14234050data;
}

char *Hex14244050data(void)
{
	return BmsData.str14244050data;
}

char *Hex14498250data(void)
{
	return BmsData.str14498250data;
}

char *Hex18265040data(void)
{
	return BmsData.str18265040data;
}

char *Hex18275040data(void)
{
	return BmsData.str18275040data;
}

char *Hex18305040data(void)
{
	return BmsData.str18305040data;
}

char *Hex184A5010data(void)
{
	return BmsData.str184A5010data;
}

char *Hex18511040data(void)
{
	return BmsData.str18511040data;
}

char *HexA3data(void)
{
	return BmsData.strA3data;
}




float GetBvValue(void)
{
   return appl_params_list.BV;
}

float GetAmpValue(void)
{
	return appl_params_list.AMP;
}

float GetRPMValue(void)
{
	return appl_params_list.RPM;
}


int GetSocValue(void)
{
  return appl_params_list.SOC;
}

int GetSoHValue(void)
{
	return appl_params_list.SOH;
}


int GetMaxTemprValue(void)
{
	return appl_params_list.MTB;
}

int GetLowTemprValue(void)
{
	return appl_params_list.LTB;
}


float GetMaxCellVolt(void)
{
	return appl_params_list.MCV;
}

float GetMinCellVolt(void)
{
	return appl_params_list.LCV;
}

float GetOdoValue(void)
{
	return appl_params_list.ODO;
}

int GetVehicleStatus(void)
{
	return appl_params_list.VS;
}

int GetVehicleRange(void)
{
	return appl_params_list.RemRange;
}

uint8_t* GetBmsFalutStatus(void)
{
	return appl_params_list.bFC;
}

uint8_t* GetCtrlFalutStatus(void)
{
	return appl_params_list.cFC;
}

char *GetCellStrings(void)
{
//	strcat(Cell_string,"[");
//	for(int i = 0; i < 30; i++)
//	{
//		if(appl_params_list.Cell_str[i] == 0)
//		{
//			break;
//		}
//	    sprintf(Cell_string, "%f",appl_params_list.Cell_str[i]);
//	}
//	strcat(Cell_string,"]");
	sprintf(Cell_string, "[%4.3f,%4.3f,%4.3f,%4.3f,%4.3f,%4.3f,%4.3f,%4.3f,%4.3f,%4.3f,%4.3f,%4.3f,%4.3f,%4.3f,%4.3f,%4.3f,%4.3f,%4.3f,%4.3f,%4.3f,%4.3f,%4.3f,%4.3f,%4.3f,%4.3f,%4.3f,%4.3f]",appl_params_list.Cell_str[0],appl_params_list.Cell_str[1],appl_params_list.Cell_str[2],appl_params_list.Cell_str[3],appl_params_list.Cell_str[4],appl_params_list.Cell_str[5],appl_params_list.Cell_str[6],appl_params_list.Cell_str[7],appl_params_list.Cell_str[8],appl_params_list.Cell_str[9],appl_params_list.Cell_str[10],appl_params_list.Cell_str[11],appl_params_list.Cell_str[12],appl_params_list.Cell_str[13],appl_params_list.Cell_str[14],appl_params_list.Cell_str[15],appl_params_list.Cell_str[16],appl_params_list.Cell_str[17],appl_params_list.Cell_str[18],appl_params_list.Cell_str[19],appl_params_list.Cell_str[20],appl_params_list.Cell_str[21],appl_params_list.Cell_str[22],appl_params_list.Cell_str[23],appl_params_list.Cell_str[24],appl_params_list.Cell_str[25],appl_params_list.Cell_str[26]);
	return Cell_string;
}



void SetCanStringEmpty(void)
{
	 strcpy(BmsData.strA3data,"Empty");
	 strcpy(BmsData.str10281050data,"Empty");
	 strcpy(BmsData.str1038FF50data,"Empty");
	 strcpy(BmsData.str104E1050data,"Empty");
	 strcpy(BmsData.str104FFF50data,"Empty");
	 strcpy(BmsData.str14234050data,"Empty");
	 strcpy(BmsData.str14244050data,"Empty");
	 strcpy(BmsData.str14498250data,"Empty");
	 strcpy(BmsData.str18265040data,"Empty");
	 strcpy(BmsData.str18275040data,"Empty");
 	 strcpy(BmsData.str18305040data,"Empty");
	 strcpy(BmsData.str184A5010data,"Empty");
	 strcpy(BmsData.str18511040data,"Empty");
}

void reset_application_parameter_list(void)
{
    memset(&appl_params_list, 0, sizeof(appl_params_list));
}

