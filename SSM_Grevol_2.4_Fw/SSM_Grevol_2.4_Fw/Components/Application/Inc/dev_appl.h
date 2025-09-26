#pragma once

/* obd2 status types */
typedef enum appls_status_type_e
{

    APPL_STATUS_OK = 0x00,
    APPL_STATUS_ERROR = 0x01,
    APPL_STATUS_NO_DATA = 0x02,
    APPL_STATUS_INIT_ERR = 0x03,

} ApplStatusType;


typedef enum DTC_status_type_e
{
   NULL_DTC = 0,
   CLEAR_DTCS = 1,
} DtcStatusType;


/**
 * @brief start device application
 * @retval 0 OK. 1 NOT_OK
 */
int start_device_main_application(void);
int GetImbFlashStatus(void);
int GetImbStatus(void);
int GetCtrlImbstatus(void);
int dtc_error_command(void);
