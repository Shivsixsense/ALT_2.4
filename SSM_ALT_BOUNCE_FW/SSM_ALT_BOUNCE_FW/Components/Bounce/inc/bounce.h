/*
 * quantum.h
 *
 *  Created on: Aug 22, 2024
 *      Author: apple
 */

#ifndef BOUNCE_INC_BOUNCE_H_
#define BOUNCE_INC_BOUNCE_H_


typedef struct BmsDataString{
	char strA3data[17];
	char str10281050data[17];
	char str1038FF50data[17];
	char str104E1050data[17];
	char str104FFF50data[17];
	char str14234050data[17];
	char str14244050data[17];
	char str14498250data[17];
	char str18265040data[17];
	char str18275040data[17];
	char str18305040data[17];
	char str184A5010data[17];
	char str18511040data[17];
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
int GetLowTemprValue(void);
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

char *Hex10281050data(void);
char *Hex1038FF50data(void);
char *Hex104E1050data(void);
char *Hex104FFF50data(void);
char *Hex14234050data(void);
char *Hex14244050data(void);
char *Hex14498250data(void);
char *Hex18265040data(void);
char *Hex18275040data(void);
char *Hex18305040data(void);
char *Hex184A5010data(void);
char *Hex18511040data(void);
char *HexA3data(void);
void SetCanStringEmpty(void);
int GetBmsImbStatus(void);
int GetOtaStatus(void);
int  initialise_kientetic_Bms(void);
int rte_send_can_message_to_queue(void *canFrame, U32 waitTimeout);

#endif /* BOUNCE_INC_BOUNCE_H_ */
