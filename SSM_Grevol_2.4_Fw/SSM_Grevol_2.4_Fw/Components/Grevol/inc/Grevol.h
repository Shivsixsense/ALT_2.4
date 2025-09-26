/*
 * quantum.h
 *
 *  Created on: Aug 22, 2024
 *      Author: apple
 */

#ifndef LECTRIX_INC_LECTRIX_H_
#define LECTRIX_INC_LECTRIX_H_

#include "system_types.h"

typedef struct BmsDataString{
	char str0x18530902data[17];
	char str0x18430203data[17];
	char strD0data[17];
	char strD1data[17];
	char strD2data[17];
	char strD3data[17];
	char strD4data[17];
	char strD5data[17];
	char strD6data[17];
	char strD7data[17];
	char strD8data[17];
	char strD9data[17];
	char strDAdata[17];
	char strDBdata[17];
	char strDCdata[17];
	char strDDdata[17];
	char strDEdata[17];
	char strE0data[17];
	char strE1data[17];
	char strE3data[17];
	char strE4data[17];
	char str14520905[17];
}BmsDataString;

typedef enum ota_status_type_e
{
	OTA_NOT_READY = 0,
	OTA_READY = 1,
} ota_by_can_status_type;


char *Hex18530902data(void);

char *Hex18430203data(void);

char *HexD0data(void);

char *HexD1data(void);

char *HexD2data(void);

char *HexD3data(void);

char *HexD4data(void);

char *HexD5data(void);

char *HexD6data(void);

char *HexD7data(void);

char *HexD8data(void);

char *HexD9data(void);

char *HexDAdata(void);

char *HexDBdata(void);

char *HexDCdata(void);

char *HexDDdata(void);

char *HexDEdata(void);

char *HexE0data(void);

char *HexE1data(void);

char *HexE3data(void);

char *HexE4data(void);

char *Hex14520905data(void);

int GetVehicleImbstatus(void);
void SetCanStringEmpty(void);
int GetBmsImbStatus(void);
int GetOtaStatus(void);
int initialise_Quantum_Bms(void);
int rte_send_can_message_to_queue(void *canFrame, U32 waitTimeout);

#endif /* LECTRIX_INC_LECTRIX_H_ */
