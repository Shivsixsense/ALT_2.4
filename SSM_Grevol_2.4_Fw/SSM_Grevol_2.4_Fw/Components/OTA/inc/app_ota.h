/*
 * app_ota.h
 *
 *  Created on: Dec 14th, 2023
 *      Author: Das, Somen
 *
 * @brief: Application Ota feature implemented
 */
#pragma once


#define OTA_CHECK_TIMER_INTERVAL 10000
#define OTA_CONFIG_FILE_NAME "/master_boot_cfg.conf"
#define OTA_FLASH_FILE_NAME "/program_fw.srec"

/** gsm status types */
typedef enum Ota_dev_status_type_e
{
	OTA_OK = 0,
	OTA_ERROR = 1,
	OTA_NO_RSP = 2,
	OTA_BUSY = 3,
    OTA_NO_NEW_VERSION = 4,
    OTA_NEW_VERSION = 5,
	OTA_FW_SIZE_ERROR = 6,
	OTA_FW_SIZE_OK = 8,
	OTA_CNF_ERR = 9,
	OTA_CNF_FILE_DOWNLOADED = 10,
} ota_status_type;



/**
 * @brief Initialize the device OTA feature
*/
void init_device_ota(void);

/**
 * @brief run_device_ota
*/
void run_device_ota(void);

/**
 * @brief Ota_check_for_new_software_on_server
 * 
 * @return OTA_NEW_VERSION : OTA_NO_NEW_VERSION if there is a new version available
*/
int Ota_check_for_new_software_on_server(void);

/**
 * @brief Ota_download_new_software
 * 
 * @return OTA_OK : OTA_OK if download is success
*/
int Ota_download_new_software(void);

int FileSrecVerifyChecksum(const char *line);

int GetFwSize(void);
char *GetDeviceFwVersion(void);
