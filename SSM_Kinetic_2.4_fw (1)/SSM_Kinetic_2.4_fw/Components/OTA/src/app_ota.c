
#include "app_ota.h"
#include "gsm_com.h"
#include "storage.h"
#include "w25qxx.h"
#include "w25qxx_littlefs.h"
#include "cmsis_os.h"
#include "ctype.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/******************************************************************************
 * Marco Defs
 *****************************************************************************/

/* Debug Log tag */
#define TAG "APPL "

/* OTA Request Define */
#define OTA_HOST_URL "http://shinobi.sixsensemobility.com"
#define OTA_HOST_PATH "/api/v1/firmware/latest?project=ALT-KNT2POINT4-POC&org=ALT&build=test"

#define _STRING_TRIM_LAST(Str) Str[(strlen(Str) - 1)] = 0

/******************************************************************************
 * Type Defs
 *****************************************************************************/

typedef struct app_ota_runtime_data_t
{
    char server_rsp_data[1024];
    char downloadUri[200];
    char version[20];
    int fw_size;

} app_ota_runtime_data;

/* Device firmware version */
char dev_fw_version[] = "KNT-06-11092025-1";

/* Ota timer handler */
uint32_t OtaCheckTimer = 0;

/******************************************************************************
 * Global variables
 *****************************************************************************/

/******************************************************************************
 * Local variables
 *****************************************************************************/

static app_ota_runtime_data runtime_info;

/******************************************************************************
 * Local Function Prototypes
 *****************************************************************************/
static int validate_srec_file_checksum(const char *fileName);
//static int FileSrecVerifyChecksum(const char *line);
static int8_t FileLibHexStringToByte(const char *hexstring);
/**
 * @brief parse_ota_server_response
 */
static int parse_ota_server_response(app_ota_runtime_data *runtime);

/**
 * @brief check_boot_config_software_version
 */
// static int check_boot_config_software_version(app_ota_runtime_data *runtime);

/******************************************************************************
 * Global Function Definations
 *****************************************************************************/

/**
 * @brief Initialize the device OTA feature
 */
void init_device_ota(void)
{
    StartTimer(OtaCheckTimer, OTA_CHECK_TIMER_INTERVAL);
}

/**
 * @brief run_device_ota
 */
void run_device_ota(void)
{
//    if (IsTimerElapsed(OtaCheckTimer))
//    {
//        ResetTimer(OtaCheckTimer, OTA_CHECK_TIMER_INTERVAL);

        print_logln("[OTA] Checking update from server");

        if (Ota_check_for_new_software_on_server() == OTA_NEW_VERSION)
        {
            print_logln("[OTA] File Download initiated");

            if (Ota_download_new_software() == OTA_OK)
            {
                print_logln("[OTA] OTA OK || SYSTEM should reset here");
                HAL_NVIC_SystemReset();
            }

            print_logln("[OTA ERR] File Download Failed");
        }
   // }
}

/**
 * @brief Ota_check_for_new_software_on_server
 *
 * @return OTA_NEW_VERSION : OTA_NEW_VERSION if there is a new version available
 */
int Ota_check_for_new_software_on_server(void)
{
    if (gsm_send_http_get_request(OTA_HOST_URL OTA_HOST_PATH, NULL, runtime_info.server_rsp_data) == GSM_OK)
    {
        /* OTA_NEW_VERSION if there is a new version available */
        return parse_ota_server_response(&runtime_info);
    }
    return OTA_ERROR;
}

/**
 * @brief Ota_download_new_software
 *
 * @return OTA_OK : OTA_OK if download is success
 */
int Ota_download_new_software(void)
{
    // char url[] = "http://artifactory.sixsensemobility.com/artifactory/sixsense/tadpole/obd-firmware-test/obd-firmware-test-newfw-02-65-1440.srec";
    int size = 0;

    size = file_delete_file(OTA_FLASH_FILE_NAME);
    size = file_delete_file(OTA_CONFIG_FILE_NAME);

        if (gsm_download_file(runtime_info.downloadUri, OTA_FLASH_FILE_NAME) == GSM_OK)
        {
            size = file_get_file_size(OTA_FLASH_FILE_NAME);
            if (size == runtime_info.fw_size)
            {
                if (validate_srec_file_checksum(OTA_FLASH_FILE_NAME) == OTA_OK)
                {
                    char msg[50];
                    memset(msg, 0, 50);
                    // file_create_new_file(OTA_CONFIG_FILE_NAME);
                    sprintf(msg, "%s,program_fw.srec,START\n", runtime_info.version);
                    file_write_to_file(OTA_CONFIG_FILE_NAME, msg, strlen(msg));
                    vTaskDelay(100);
                    return OTA_OK;
                }
                else
                {
                    print_logln("[OTA ERR] Download File checksum error");
                }
            }
            else
            {
                print_logln("[OTA ERR] Download File Size error");
            }
        }
        else
        {
            print_logln("[OTA ERR] Download Failed");
        }

    return OTA_ERROR;
}

/******************************************************************************
 * Local Function Definations
 *****************************************************************************/

static int validate_srec_file_checksum(const char *fileName)
{
    lfs_file_t lfs_srec;
    char line[255];
    char *linePtr = NULL;

    if (lfs_file_open(&littlefs, &lfs_srec, OTA_FLASH_FILE_NAME, LFS_O_RDONLY) == LFS_ERR_OK)
    {
        while ((linePtr = Ltf_gets(line, sizeof(line), &lfs_srec, &littlefs)) != NULL)
        {
            if (FileSrecVerifyChecksum(line) != OTA_OK)
            {
                print_logln("[OTA ERR] SREC checksum not match");
                print_logln("[SREC] %s", line);
                lfs_file_close(&littlefs, &lfs_srec);
                lfs_remove(&littlefs, OTA_FLASH_FILE_NAME);
                return OTA_ERROR;
            }

            if (line[1] == '7')
            {
                break;
            }
        }

        lfs_file_close(&littlefs, &lfs_srec);
        return OTA_OK;
    }
    else
    {
        print_logln("[OTA ERR] SREC File not opened for checksum");
    }
    return OTA_ERROR;
}
/**
 * @brief extract JSON key value in int
 */
int extract_int_from_json(char *json, int *outVal, const char *key)
{
    char *c_key = strstr(json, key);
    if (c_key != NULL)
    {
        c_key = strstr(c_key, ":");
        *outVal = atoi(&c_key[1]);
        return OTA_OK;
    }
    return OTA_ERROR;
}

/**
 * @brief extract JSON key value in string
 */
int extract_str_from_json(char *json, char *outStr, const char *key)
{
    char tokenStr[200];
    char *c_key = strstr(json, key);
    if (c_key != NULL)
    {
        c_key = strstr(c_key, ":");
        strcpy(tokenStr, c_key);
        c_key = strtok(tokenStr, "\"");
        c_key = strtok(NULL, "\"");
        strcpy(outStr, c_key);
        return OTA_OK;
    }
    return OTA_ERROR;
}
/**
 * @brief parse_ota_server_response
 */
static int parse_ota_server_response(app_ota_runtime_data *runtime)
{

    /* update Version */
    if (extract_str_from_json(runtime->server_rsp_data, runtime->version, "version") != OTA_OK)
    {
        return OTA_NO_RSP;
    }

    /* update uri */
    if (extract_str_from_json(runtime->server_rsp_data, runtime->downloadUri, "downloadUri") != OTA_OK)
    {
        return OTA_NO_RSP;
    }

    /* update size */
    if (extract_int_from_json(runtime->server_rsp_data, &runtime->fw_size, "size") != OTA_OK)
    {
        return OTA_FW_SIZE_ERROR;
    }

    print_logln("[OTA] Device ver: %s", dev_fw_version);
    print_logln("[OTA] Server ver: %s", runtime->version);
    print_logln("[OTA] File Size: %lu", runtime->fw_size);

    //    if (check_boot_config_software_version(runtime) == OTA_CNF_FILE_DOWNLOADED)
    //    {
    //        print_logln("[OTA] SREC file already downloaded");
    //        return OTA_NO_NEW_VERSION;
    //    }

    if (memcmp(dev_fw_version, runtime->version, strlen(dev_fw_version)) != 0)
    {
        return OTA_NEW_VERSION;
    }
    return OTA_NO_NEW_VERSION;
}

/**
 * @brief check_boot_config_software_version
 */
// static int check_boot_config_software_version(app_ota_runtime_data *runtime)
//{
//     char line[50];
//     const char delimiter[] = ",";
//
//     if (file_is_file_exist(OTA_CONFIG_FILE_NAME) != LFS_ERR_OK)
//     {
//         print_logln("[OTA WRN] No cnf file");
//         return OTA_CNF_ERR;
//     }
//
//     if (file_read_line(OTA_CONFIG_FILE_NAME, line, 50) > 0)
//     {
//         char *token = strtok(line, delimiter);
//         if (token == NULL)
//         {
//             return OTA_CNF_ERR;
//         }
//
//         print_logln("[OTA] Config ver: %s", token);
//
//         if (strcmp(runtime->version, token) == 0)
//         {
//             return OTA_CNF_FILE_DOWNLOADED;
//         }
//     }
//
//     return OTA_NEW_VERSION;
// }

int GetFwSize(void)
{
    return runtime_info.fw_size;
}

/**
 ** \brief     Inspects an S1, S2 or S3 line from a Motorola S-Record file to
 **            determine if the checksum at the end is corrrect.
 ** \param     line An S1, S2 or S3 line from the S-Record.
 ** \return    BLT_TRUE if the checksum is correct, BLT_FALSE otherwise.
 **
 ****************************************************************************************/
int FileSrecVerifyChecksum(const char *line)
{
    uint16_t bytes_on_line;
    int8_t checksum = 0;

    /* adjust pointer to point to byte count value */
    line += 2;
    /* read out the number of byte values that follow on the line */
    bytes_on_line = FileLibHexStringToByte(line);
    /* byte count is part of checksum */
    checksum += bytes_on_line;
    /* adjust pointer to the first byte of the address */
    line += 2;
    /* add byte values of address and data, but not the final checksum */
    do
    {
        /* add the next byte value to the checksum */
        checksum += FileLibHexStringToByte(line);
        /* update counter */
        bytes_on_line--;
        /* point to next hex string in the line */
        line += 2;
    } while (bytes_on_line > 1);
    /* the checksum is calculated by summing up the values of the byte count, address and
     * databytes and then taking the 1-complement of the sum's least signigicant byte */
    checksum = ~checksum;
    /* finally verify the calculated checksum with the one at the end of the line */
    if (checksum != FileLibHexStringToByte(line))
    {
        print_logln("[OTA ERR] SREC checksum calc %d", checksum);
        /* checksum incorrect */
        return OTA_ERROR;
    }
    /* still here so the checksum was correct */
    return OTA_OK;
} /*** end of FileSrecVerifyChecksum ***/

/**
 ** \brief     Helper function to convert a sequence of 2 characters that represent
 **            a hexadecimal value to the actual byte value.
 **              Example: FileLibHexStringToByte("2f")  --> returns 47.
 ** \param     hexstring String beginning with 2 characters that represent a hexa-
 **                      decimal value.
 ** \return    The resulting byte value.
 **
 ****************************************************************************************/
static int8_t FileLibHexStringToByte(const char *hexstring)
{
    int8_t result = 0;
    char c;
    int8_t counter;

    /* a hexadecimal character is 2 characters long (i.e 0x4F minus the 0x part) */
    for (counter = 0; counter < 2; counter++)
    {
        /* read out the character */
        c = toupper((int16_t)(hexstring[counter]));
        /* check that the character is 0..9 or A..F */
        if ((c < '0') || (c > 'F') || ((c > '9') && (c < 'A')))
        {
            /* character not valid */
            return 0;
        }
        /* convert character to 4-bit value (check ASCII table for more info) */
        c -= '0';
        if (c > 9)
        {
            c -= 7;
        }
        /* add it to the result */
        result = (result << 4) + c;
    }
    /* return the results */
    return result;
}

char *GetDeviceFwVersion(void)
{
    return dev_fw_version;
}
