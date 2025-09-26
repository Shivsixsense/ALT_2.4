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
#include "grevol.h"
/******************************************************************************
 * Marco Defs
 *****************************************************************************/

/* Debug Log tag */

#define TAG " Grevol "

#define IMBSPEEDTHRESHOLD  3
/******************************************************************************
 * Type Defs
 *****************************************************************************/

/******************************************************************************
 * Global variables
 *****************************************************************************/

extern IWDG_HandleTypeDef hiwdg;

xQueueHandle CanGrevolTxQueue;
static xTaskHandle Grevol_task_h = NULL;
static xTaskHandle Grevol_tx_task_h = NULL;
extern uint8_t rx_can_flag ;
/******************************************************************************
 * Local variables
 *****************************************************************************/

BmsDataString BmsData;

uint16_t NoResponseCnt = 0;
uint8_t MctrlImb_ack = 0;
uint8_t Vehicle_speed = 0;
uint8_t just_off = 0;
uint8_t init_ota = 1;

uint8_t imb_true = 0 , imb_false = 0 , ctrl_imb_true = 0, ctrl_imb_false = 0;


// uint32_t BMS_Id []= {
//  	0xBB,
//  	0xC3,
// };

/******************************************************************************
 * LOCAL FUNCTION PROTOTYPES
 *****************************************************************************/

static void quantum_receive_message_task(void *args);
static void quantum_tx_pulse_message_task(void *args);
void update_Quantum_application_parameter_list(CAN_User_msg *response);
void hexArrayToHexString( unsigned char *hex_array, char *result_str);
/******************************************************************************
 * GLOBAL FUNCTION DEFINITIONS
 *****************************************************************************/



/** Global Fucntion Definations */

int initialise_Quantum_Bms(void)
{

    CanGrevolTxQueue = xQueueCreate(CAN_RX_QUEUE_LEN, sizeof(CAN_User_msg));
    /* create isotp rx task to handle rx can frames */
    if (xTaskCreate(quantum_receive_message_task, "Bms_receive_message_task", 1024, NULL, CAN_SERVICE_TASK_PRIORITY, &Grevol_task_h) != pdPASS)
    {
        /* something serious is wrong */
        return 1;
    }
    /* create isotp rx task to handle rx can frames */
	if (xTaskCreate(quantum_tx_pulse_message_task, "Bms_transmitt_message_task", 1024, NULL, CAN_SERVICE_TASK_PRIORITY, &Grevol_tx_task_h) != pdPASS)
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
        if (xQueueReceive(CanGrevolRxQueue, &rxFrame, pdMS_TO_TICKS(portMAX_DELAY)) == pdPASS)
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
  	    HAL_IWDG_Refresh(&hiwdg);
		memset(TxFrame.data,0,8);

  	    if(GetImbFlashStatus() == 0)
		{
			if(ctrl_imb_false == 0)
			{
				ctrl_imb_false = 1;
				ctrl_imb_true = 0;
				memset(TxFrame.data,0,8);
				TxFrame.ExtId = 0x18530902;
				rte_send_can_message_to_queue(&TxFrame,1000);
			}
		}
		else if(GetImbFlashStatus() == 1)
		{
			if(ctrl_imb_true == 0)
			{
				ctrl_imb_true = 1;
				ctrl_imb_false = 0;
				memset(TxFrame.data,0,8);
				TxFrame.data[0] = 0x01;
				TxFrame.ExtId = 0x18530902;
				rte_send_can_message_to_queue(&TxFrame,1000);
			}
		}


		TxFrame.ExtId = 0x10FD152D;
		rte_send_can_message_to_queue(&TxFrame,1000);
		vTaskDelay(pdMS_TO_TICKS(200));

		if(( GetImbStatus() == 0))
	    {
		   if( imb_false == 0)
		   {
			  TxFrame.ExtId = 0x10FD1521;
			  rte_send_can_message_to_queue(&TxFrame,1000);
			  imb_false = 1;
			  imb_true = 0;

		   }
	    }
	    else if(GetImbStatus() == 1)
	    {
		   if((imb_true == 0))
		   {
			  TxFrame.ExtId = 0x10FD1520;
			  rte_send_can_message_to_queue(&TxFrame,1000);
			  imb_true = 1;
			  imb_false = 0;
		   }
	    }
    	vTaskDelay(pdMS_TO_TICKS(500));

    	if(rx_can_flag == 2)
		{
			NoResponseCnt++;
			if(NoResponseCnt > 20)
			{
				 /* Reset All can data Strings */
			     SetCanStringEmpty();
				 NoResponseCnt = 0;
				 Vehicle_speed = 0;
			}
		}
    	rx_can_flag = 2;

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
	if(xQueueSendToBack(CanGrevolTxQueue, canFrame, pdMS_TO_TICKS(waitTimeout)) != pdPASS)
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
	       case 0x18430203:
		   {
			   hexArrayToHexString(response->data , BmsData.str0x18430203data);
			   break;
		   }

	       case 0x18530902:
		   {
		       hexArrayToHexString(response->data , BmsData.str0x18530902data);
			   break;
		   }



	       case 0x14520905:
	       {
	    	  MctrlImb_ack = hexToDecimal(response->data,1,7);
			  hexArrayToHexString(response->data , BmsData.str14520905);
		      break;
	       }

	       case 0x19FF01D0:
	       {
			  hexArrayToHexString(response->data , BmsData.strD0data);
	      	  break;
	       }

	       case 0x19FF01D1:
		   {
			  hexArrayToHexString(response->data , BmsData.strD1data);
			  break;
		   }

	       case 0x19FF01D2:
		   {
		      hexArrayToHexString(response->data , BmsData.strD2data);
			  break;
		   }

	       case 0x19FF01D3:
		   {
		      hexArrayToHexString(response->data , BmsData.strD3data);
			  break;
		   }

	       case 0x19FF01D4:
		   {
			  hexArrayToHexString(response->data , BmsData.strD4data);
			  break;
		   }

		   case 0x19FF01D5:
		   {
			  hexArrayToHexString(response->data , BmsData.strD5data);
			  break;
		   }

		   case 0x19FF01D6:
		   {
			  hexArrayToHexString(response->data , BmsData.strD6data);
			  break;
		   }

		   case 0x19FF01D7:
		   {
			  hexArrayToHexString(response->data , BmsData.strD7data);
			  break;
		   }

	       case 0x19FF01D8:
		   {
			  hexArrayToHexString(response->data , BmsData.strD8data);
			  break;
		   }

		   case 0x19FF01D9:
		   {
			  hexArrayToHexString(response->data , BmsData.strD9data);
			  break;
		   }

		   case 0x19FF01DA:
		   {
		      hexArrayToHexString(response->data , BmsData.strDAdata);
			  break;
		   }

		   case 0x19FF01DB:
		   {
		      hexArrayToHexString(response->data , BmsData.strDBdata);
			  break;
		   }

		   case 0x19FF01DC:
		   {
			  hexArrayToHexString(response->data , BmsData.strDCdata);
			  break;
		   }

		   case 0x19FF01DD:
		   {
			  hexArrayToHexString(response->data , BmsData.strDDdata);
			  break;
		   }

		   case 0x19FF01DE:
		   {
		      hexArrayToHexString(response->data , BmsData.strDEdata);
			  break;
		   }

		   case 0x19FF01E0:
		   {
		      hexArrayToHexString(response->data , BmsData.strE0data);
			  break;
		   }

		   case 0x19FF01E1:
		   {
			  hexArrayToHexString(response->data , BmsData.strE1data);
			  break;
		   }

		   case 0x19FF01E3:
		   {
			  hexArrayToHexString(response->data , BmsData.strE3data);
			  break;
		   }

		   case 0x19FF01E4:
		   {
			  hexArrayToHexString(response->data , BmsData.strE4data);
			  break;
		   }

		   default:
		   {
			  break;
		   }
	  }

}


void hexArrayToHexString( unsigned char *hex_array, char *result_str)
{
    for (int i = 0; i < 8; i++) {
        sprintf(result_str + 2 * i, "%02x", hex_array[i]);
    }
}






void SetCanStringEmpty(void)
{
	memset(&BmsData, 0, sizeof(BmsData));
	strcpy(BmsData.strD0data,"Empty");
	strcpy(BmsData.strD1data,"Empty");
	strcpy(BmsData.strD2data,"Empty");
	strcpy(BmsData.strD3data,"Empty");
	strcpy(BmsData.strD4data,"Empty");
	strcpy(BmsData.strD5data,"Empty");
	strcpy(BmsData.strD6data,"Empty");
	strcpy(BmsData.strD7data,"Empty");
	strcpy(BmsData.strD8data,"Empty");
	strcpy(BmsData.strD9data,"Empty");
	strcpy(BmsData.strDAdata,"Empty");
	strcpy(BmsData.strDBdata,"Empty");
	strcpy(BmsData.strDCdata,"Empty");
	strcpy(BmsData.strDDdata,"Empty");
	strcpy(BmsData.strDEdata,"Empty");
	strcpy(BmsData.strE0data,"Empty");
	strcpy(BmsData.strE1data,"Empty");
	strcpy(BmsData.strE3data,"Empty");
	strcpy(BmsData.strE4data,"Empty");
	strcpy(BmsData.str14520905,"Empty");
	strcpy(BmsData.str0x18430203data,"Empty");
	strcpy(BmsData.str0x18530902data,"Empty");
}

char *Hex18430203data(void)
{
	return BmsData.str0x18530902data;
}

char *Hex18530902data(void)
{
	return BmsData.str0x18530902data;
}

char *HexD0data(void)
{
	return BmsData.strD0data;
}

char *HexD1data(void)
{
	return BmsData.strD1data;
}

char *HexD2data(void)
{
	return BmsData.strD2data;
}

char *HexD3data(void)
{
	return BmsData.strD3data;
}

char *HexD4data(void)
{
	return BmsData.strD4data;
}

char *HexD5data(void)
{
	return BmsData.strD5data;
}

char *HexD6data(void)
{
	return BmsData.strD6data;
}

char *HexD7data(void)
{
	return BmsData.strD7data;
}

char *HexD8data(void)
{
	return BmsData.strD8data;
}

char *HexD9data(void)
{
	return BmsData.strD9data;
}

char *HexDAdata(void)
{
	return BmsData.strDAdata;
}

char *HexDBdata(void)
{
	return BmsData.strDBdata;
}

char *HexDCdata(void)
{
	return BmsData.strDCdata;
}

char *HexDDdata(void)
{
	return BmsData.strDDdata;
}

char *HexDEdata(void)
{
	return BmsData.strDEdata;
}

char *HexE0data(void)
{
	return BmsData.strE0data;
}

char *HexE1data(void)
{
	return BmsData.strE1data;
}

char *HexE3data(void)
{
	return BmsData.strE3data;
}

char *HexE4data(void)
{
	return BmsData.strE4data;
}

char *Hex14520905data(void)
{
	return BmsData.str14520905;
}


int GetVehicleImbstatus(void)
{
	return MctrlImb_ack;
}
