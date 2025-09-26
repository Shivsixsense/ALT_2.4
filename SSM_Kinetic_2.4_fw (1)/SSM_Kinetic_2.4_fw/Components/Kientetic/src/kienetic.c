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

#include "../inc/kienetic.h"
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
void hexArrayToHexString( unsigned char *hex_array, char *result_str);
static float CalBattAmpValue(uint8_t *data);
static uint8_t CalBattSOCValue(uint8_t *data);
static float CalOdoValue(uint8_t *data);
static float CalRPMValue(uint8_t *data);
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

    	TxFrame.ExtId = 0x18F007D0;
    	memset(TxFrame.data,0,8);
  	    HAL_IWDG_Refresh(&hiwdg);
//  	    if((GetImbStatus() == 1) && (imb_true == 0))
//  	    {
//  	       imb_true = 1;
//  	       imb_false = 0;
//           TxFrame.data[0] = imb_value[GetImbStatus()];
//           rte_send_can_message_to_queue(&TxFrame,1000);
//           vTaskDelay(pdMS_TO_TICKS(100));
//  	    }
//
//  	    if((GetImbStatus() == 0) && (imb_false == 0))
//		{
//		   imb_true = 0;
//  	       imb_false = 1;
		   TxFrame.data[0] = imb_value[GetImbStatus()];
		   rte_send_can_message_to_queue(&TxFrame,1000);
		   vTaskDelay(pdMS_TO_TICKS(100));
//		}


//    	rte_send_can_message_to_queue(&TxFrame,1000);
//    	vTaskDelay(pdMS_TO_TICKS(50));

//    	memset(TxFrame.data,0,8);
//
//    	for(int i =0;i <= 19;i++)
//    	{
//    		TxFrame.ExtId = BMS_Id[i];
//    		rte_send_can_message_to_queue(&TxFrame,1000);
//    		vTaskDelay(pdMS_TO_TICKS(50));
//    	}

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

		 case 0x18000201:
		 {
			 appl_params_list.VS = hexToDecimal(response->data, 1, 0);
			 appl_params_list.SPD = hexToDecimal(response->data, 1, 1);
			 appl_params_list.cTMP = hexToDecimal(response->data, 1, 2) + 50;
			 appl_params_list.mTMP = hexToDecimal(response->data, 1, 3) + 50;
			 //appl_params_list.ODO = (hexToDecimal(response->data, 4, 3) * 0.1);
		    hexArrayToHexString(response->data , BmsData.str0x18000201data);
		    CalOdoValue(response->data);
		    break;
		 }

		  case 0x18000202:
		  {
		     hexArrayToHexString(response->data , BmsData.str0x18000202data);
			 //appl_params_list.RPM = (hexToDecimal(response->data, 2, 6))
		     CalRPMValue(response->data);
		     break;
		  }

		  case 0x18000203:
		  {
			 hexArrayToHexString(response->data , BmsData.str0x18000203data);
			 break;
		  }

		  case 0x18F002D0:
		  {
			 hexArrayToHexString(response->data , BmsData.str0x18F002D0data);
			 break;
		  }

		  case 0x18F003D0:
		  {
			 hexArrayToHexString(response->data , BmsData.str0x18F003D0data);
			 break;
		  }

		  case 0x18F004D0:
		  {
			 hexArrayToHexString(response->data , BmsData.str0x18F004D0data);
			 break;
		  }

		  case 0x18FF8284:
		  {
				 appl_params_list.BV = (hexToDecimal(response->data, 1, 5));
				 CalBattAmpValue(response->data);
				 CalBattSOCValue(response->data);
			 hexArrayToHexString(response->data , BmsData.str0x18FF8284data);
			 break;
		  }

		  case 0x18FF4BD0:
		  {
			 hexArrayToHexString(response->data , BmsData.str0x18FF4BD0data);
			 break;
		  }

		  case 0x1081827E:
		  {
			 hexArrayToHexString(response->data , BmsData.str0x1081827Edata);
			 break;
		  }

		  case 0x1101007E:
		  {
			 hexArrayToHexString(response->data , BmsData.str0x1101007Edata);
			 break;
		  }


		  case 0x600:
		  {
			 hexArrayToHexString(response->data , BmsData.str600data);
			 break;
		  }
		  case 0x601:
		  {
			 hexArrayToHexString(response->data , BmsData.str601data);
			 break;
		  }
		  case 0x602:
		  {
			 hexArrayToHexString(response->data , BmsData.str602data);
			 break;
		  }
		  case 0x603:
		  {
			 hexArrayToHexString(response->data , BmsData.str603data);
			 break;
		  }
		  case 0x604:
		  {
			 hexArrayToHexString(response->data , BmsData.str604data);
			 break;
		  }
		  case 0x605:
		  {
			 hexArrayToHexString(response->data , BmsData.str605data);
			 break;
		  }
		  case 0x607:
		  {
			 hexArrayToHexString(response->data , BmsData.str607data);
			 break;
		  }
		  case 0x680:
		  {
			 hexArrayToHexString(response->data , BmsData.str680data);
			 break;
		  }
		  case 0x682:
		  {
			 hexArrayToHexString(response->data , BmsData.str682data);
			 break;
		  }

		  case 0x6FE:
		  {
			 hexArrayToHexString(response->data , BmsData.str6FEdata);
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
    swapBytesHexArray(data, 6, 7, tmpr);
    appl_params_list.AMP = hexToDecimal(tmpr, 2, 0);
    appl_params_list.AMP = appl_params_list.AMP * 0.1;
    appl_params_list.AMP = 6553 - appl_params_list.AMP;
    return appl_params_list.AMP;
}

static float CalRPMValue(uint8_t *data)
{
    unsigned char tmpr[2];
    memset(tmpr, 0, 2);
    // swapBytesAndStore(Sonalika_Data.Hex18fee500,tmp,0,0);
    swapBytesHexArray(data, 6, 7, tmpr);
    appl_params_list.RPM = hexToDecimal(tmpr, 2, 0);
    appl_params_list.RPM = appl_params_list.RPM * 0.1;
    return appl_params_list.RPM;
}



static uint8_t CalBattSOCValue(uint8_t *data)
{
    unsigned char tmpr[2];
    memset(tmpr, 0, 2);
    // swapBytesAndStore(Sonalika_Data.Hex18fee500,tmp,0,0);
    swapBytesHexArray(data, 0, 1, tmpr);
    appl_params_list.SOC = hexToDecimal(tmpr, 2, 0);
   // appl_params_list.SOC = appl_params_list.SOC * 0.1;
    return appl_params_list.SOC;
}

static float CalOdoValue(uint8_t *data)
{
    unsigned char tmpr[4];
    memset(tmpr, 0, 4);
    // swapBytesAndStore(Sonalika_Data.Hex18fee500,tmp,0,0);
    swapBytesHexArray(data, 4, 7, tmpr);
    appl_params_list.ODO = hexToDecimal(tmpr, 4, 0);
    appl_params_list.ODO = appl_params_list.ODO * 0.1;
    return appl_params_list.ODO;
}



void hexArrayToHexString( unsigned char *hex_array, char *result_str)
{
    for (int i = 0; i < 8; i++) {
        sprintf(result_str + 2 * i, "%02x", hex_array[i]);
    }
}



char *Hex205data(void)
{
	return BmsData.str205data;
}

char *Hex600data(void)
{
	return BmsData.str600data;
}

char *Hex601data(void)
{
	return BmsData.str601data;
}

char *Hex602data(void)
{
	return BmsData.str602data;
}

char *Hex603data(void)
{
	return BmsData.str603data;
}

char *Hex604data(void)
{
	return BmsData.str604data;
}

char *Hex605data(void)
{
	return BmsData.str605data;
}

char *Hex607data(void)
{
	return BmsData.str607data;
}

char *Hex680data(void)
{
	return BmsData.str680data;
}

char *Hex682data(void)
{
	return BmsData.str682data;
}

char *Hex6FEdata(void)
{
	return BmsData.str6FEdata;
}

char *Hex0x18F002D0data(void)
{
	return BmsData.str0x18F002D0data;
}

char *Hex0x18F003D0data(void)
{
	return BmsData.str0x18F003D0data;
}

char *Hex0x18F004D0data(void)
{
	return BmsData.str0x18F004D0data;
}

char *Hex18000201data(void)
{
	return BmsData.str0x18000201data;
}

char *Hex18000202data(void)
{
	return BmsData.str0x18000202data;
}

char *Hex18000203data(void)
{
	return BmsData.str0x18000203data;
}

char *Hex18FF8284data(void)
{
	return BmsData.str0x18FF8284data;
}

char *Hex18FF4BD0data(void)
{
	return BmsData.str0x18FF4BD0data;
}

char *Hex1101007Edata(void)
{
	return BmsData.str0x1101007Edata;
}

char *Hex1081827Edata(void)
{
	return BmsData.str0x1081827Edata;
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
	 strcpy(BmsData.str0x18F002D0data,"Empty");
	 strcpy(BmsData.str0x18F003D0data,"Empty");
	 strcpy(BmsData.str0x18F004D0data,"Empty");
	 strcpy(BmsData.str0x18000201data,"Empty");
	 strcpy(BmsData.str0x18000202data,"Empty");
	 strcpy(BmsData.str0x18000203data,"Empty");
	 strcpy(BmsData.str0x18FF8284data,"Empty");
	 strcpy(BmsData.str0x18FF4BD0data,"Empty");
	 strcpy(BmsData.str0x1101007Edata,"Empty");
 	 strcpy(BmsData.str0x1081827Edata,"Empty");
	 strcpy(BmsData.str600data,"Empty");
	 strcpy(BmsData.str601data,"Empty");
	 strcpy(BmsData.str602data,"Empty");
	 strcpy(BmsData.str603data,"Empty");
	 strcpy(BmsData.str604data,"Empty");
	 strcpy(BmsData.str605data,"Empty");
	 strcpy(BmsData.str607data,"Empty");
	 strcpy(BmsData.str680data,"Empty");
	 strcpy(BmsData.str682data,"Empty");
	 strcpy(BmsData.str6FEdata,"Empty");

}

void reset_application_parameter_list(void)
{
    memset(&appl_params_list, 0, sizeof(appl_params_list));
}

