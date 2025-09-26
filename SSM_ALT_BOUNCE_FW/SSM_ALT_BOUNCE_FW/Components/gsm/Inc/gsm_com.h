/*
 * gsm_com.h
 *
 *  Created on: Nov 18th, 2023
 *      Author: Das, Somen
 *
 * @brief: Handle GSM module communication through AT command sets
 */
#pragma once
#include "uart_interface.h"
#include "system_util.h"
#include "stdbool.h"

#define ERROR_THRESHOLD 10

/* GSM runtime communication data */
typedef struct
{
    char _buffer[1500];
    char _readBuffer[1500];
    char _reqBuffer[1500];
    char _httpHeader[3072];
    char _command[32];
    char _get_buffer[500];
    char ATReq[255];
    char ATRsp[255];
    char imei[16];
    char time_buff[50];
    char utcString[30];
    uint8_t time_set;
    char _gpsBuffer[90];
    uint8_t ble_enable;
    uint8_t imb_status;
    char ble_client[120];
    char ble_data[250];
    char __alert[50];
    char __SimNo_[21];
    char Provider[20];
} Gsm_Runtime_info;

typedef struct
{
	char __geofence_data[100];
    char geo_latt[20];
    char geo_long[20];
	char geo_thd[10];
	float geo_lat;
	float geo_lon;
	float geo_th;
	uint8_t out;
	uint8_t in;
}Geofence_Runtime_info;


/* imb runtime communication data */
typedef struct{
	uint8_t __parking;
	uint8_t __locked;
	char imb_status[50];
}imb_Runtime_info;

/* imb runtime communication data */
typedef struct{
	uint8_t __R1;
	uint8_t __R2;
}relay_Runtime_info;

/** gsm status types */
typedef enum gsm_dev_status_type_e
{
	GSM_OK = 0,
	GSM_ERROR = 1,
	GSM_NO_RSP = 2,
	GSM_BUSY = 3,
} gsm_status_type;

/** sim status types */
typedef enum sim_status_type_e
{
	READY = 4,
	NOT_READY = 5,
} sim_status_type;


/** imb status types */
typedef enum imb_dev_status_type_e
{
	IMB_TRUE = 0,
	IMB_FALSE = 1,

} imb_status_type;

/* SIM Network Registration status */
typedef enum NetworkRegistrationState
{
	NotRegistered = 0,
	Registered,
	Searching,
	Denied,
	Unknown,
	Roaming
} NetworkRegistrationState;

typedef struct __Time_DataTypeDef
{
	uint8_t hour;
	uint8_t min;
	uint8_t sec;

	uint8_t date;
	uint8_t month;
	uint8_t year;
} Time_DataTypeDef;


typedef struct __gps_DataTypeDef{
	float gps_lat;
	float gps_long;
	uint8_t speed;
	uint8_t G_N_S;
	uint8_t G_E_W;
}gps_DataTypeDef;

/**
 * @brief initalize sim module
 * @param init_timeout wait till initiaze
 */
int init_gsm_module(void);
int Send_httpPost(char *postjsonData);
int Send_httpGet(char *fileName ,char *imei);//const char *path, char *fileName ,char *imei)
int gsm_send_http_get_request(const char *Url, const char *imei, char *responseOut);
int gsm_download_file(const char *Url, const char *StorageFileName);
int Send_httpPost_fleet(const char *resource, const char *content_type, char *postjsonData);
int get_vehicle_speed(void);
/**
 * @brief get_imei_string
 */
char *get_imei_string(void);

/**
 * @brief get_time_string
 */
const char *get_time_string(void);

const char *get_SIM_No_string(void);

const char *get_SIM_Provider_string(void);

/**
 * @brief convertToCoordinates
 */
float convertToCoordinates(double rawCoordinate);

/**
 * @brief GSM Module Error Handler
*/
void GSM_Error_Handler(void);

char * GetGps(void);
char * GetGpsLastUpdatedTime(void);
int GetRelay1Status(void);
int GetRelay2Status(void);
int set_gps(void);
void check_relay_status(void);
int ParseImbCondition(void);
int ble_send_TRUE_data(void);
int ble_send_FALSE_data(void);
int check_ble_connection(void);
int bluetooth_enable(void);
int ble_disable(void);
void initRTC(void);
int get_gps(gps_DataTypeDef *gps_data_get);
void parser_gps(uint8_t start, char gps_buffer_in[], uint8_t gps_data_out[]);
int get_time_n_date(Time_DataTypeDef *clock_data_get);
void parser_time(uint8_t start, char time_buffer_in[], uint8_t time_data_out[]);
void parser_date(uint8_t start, char date_buffer_in[], uint8_t date_data_out[]);
void parser_ble(uint8_t start, char date_buffer_in[], char date_data_out[]);
void set_clock_in_rtc(void);
void parser_network(char start, char net_buffer_in[], char net_data_out[]);
int arrayToDecimal(const char *array, int length);
int check_network_status(void);
int cle_check_connection_state(char* bleRspBuffer, char* macStrOut);
int bufferToInt(const char *buffer, int start, int len);
int parse_data(char* inBuffer, char* outBuffer, int pos,const char* delimiter);
double calculateDistance(double lat1, double lon1, double lat2, double lon2);
int isInsideGeofence(double lat, double lon, double geofenceCenterLat, double geofenceCenterLon, double geofenceRadius);
bool isDigit(char c);
int PowerDown(void);
