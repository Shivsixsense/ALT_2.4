/*
 * quantum.h
 *
 *  Created on: Aug 22, 2024
 *      Author: apple
 */

#ifndef KIENTETIC_INC_KIENETIC_H_
#define KIENTETIC_INC_KIENETIC_H_


typedef struct BmsDataString{
	char str205data[17];
	char str0x18000201data[17];
	char str0x18000202data[17];
	char str0x18000203data[17];
	char str0x18F002D0data[17];
	char str0x18F003D0data[17];
	char str0x18F004D0data[17];
	char str0x18FF8284data[17];
	char str0x18FF4BD0data[17];
	char str600data[17];
	char str601data[17];
	char str602data[17];
	char str603data[17];
	char str604data[17];
	char str605data[17];
	char str607data[17];
	char str680data[17];
	char str682data[17];
	char str6FEdata[17];
	char str0x1081827Edata[17];
	char str0x1101007Edata[17];
}BmsDataString;


typedef struct ev_appl_param_list
{
	float BV;
	float AMP;
	uint8_t SOC;
	uint8_t VS;
	uint8_t SOH;
	uint8_t NOC;
	uint8_t MTB;
	uint8_t LTB;
	uint8_t nMTB;
	uint8_t nLTB;
	float Cell_str[30];
	float MCV;
	float LCV;
	uint8_t nMCV;
	uint8_t nLCV;
	uint8_t CS;
	float RPM;
	float cTMP;
	float mTMP;
	float ODO;
	float OHr;
	uint8_t bFC[8];
	uint8_t mFC[8];
	uint8_t cFC[8];
	uint8_t BID[8];
	uint8_t BMID[8];
	uint8_t SiB;
	uint8_t SiT;
	uint8_t SPD;
	uint8_t SiS;
	uint32_t RmaH;
	uint16_t RemRange;
}EvApplParamList;

typedef enum ota_status_type_e
{
	OTA_NOT_READY = 0,
	OTA_READY = 1,
} ota_by_can_status_type;

float GetBvValue(void);
float GetAmpValue(void);
float GetRPMValue(void);
int GetSocValue(void);
int GetSoHValue(void);
int GetMaxTemprValue(void);
float GetMaxCellVolt(void);
float GetMinCellVolt(void);
float GetOdoValue(void);
int GetVehicleStatus(void);
int GetVehicleRange(void);
uint8_t* GetBmsFalutStatus(void);
uint8_t* GetCtrlFalutStatus(void);
char *GetCellStrings(void);

void reset_application_parameter_list(void);

char *Hex205data(void);
char *Hex600data(void);
char *Hex601data(void);
char *Hex602data(void);
char *Hex603data(void);
char *Hex604data(void);
char *Hex605data(void);
char *Hex607data(void);
char *Hex680data(void);
char *Hex682data(void);
char *Hex6FEdata(void);
char *Hex1101007Edata(void);
char *Hex1081827Edata(void);
char *Hex0x18F002D0data(void);
char *Hex0x18F003D0data(void);
char *Hex0x18F004D0data(void);
char *Hex18000201data(void);
char *Hex18000202data(void);
char *Hex18000203data(void);
char *Hex18FF8284data(void);
char *Hex18FF4BD0data(void);
void SetCanStringEmpty(void);
int GetBmsImbStatus(void);
int GetOtaStatus(void);
int  initialise_kientetic_Bms(void);
int rte_send_can_message_to_queue(void *canFrame, U32 waitTimeout);

#endif /* KIENTETIC_INC_KIENETIC_H_ */
