/*
 * uart_interface.h
 *
 *  Created on: Nov 18th, 2023
 *      Author: Das, Somen
 * 
 * @brief: wrapps HAL Uart API's for GSM com usage
 */
#pragma once
#include "stm32g0xx_hal.h"
#include <string.h>
#include <stdio.h>

#define UART_ROUND_BUFF_MAXLEN 255

/* Global External Variables */
extern UART_HandleTypeDef huart1;


/******************************************************************************
 * Global Function Prototypes
 *****************************************************************************/

/**
 * @brief initialize uart driver
 */
void init_uart(void);

/**
 * @brief deinitialize uart driver
 */
void deinit_uart(void);

/**
 * @brief uart_send_frame
 * @note Have to rewrite this
 */
void uart_send_frame(const char *send_command);

/**
 * @brief Available data from UART rx Buffer
*/
uint16_t uart_data_available(void);

/**
 * @brief Read data from UART rx Buffer
*/
uint8_t uart_data_read(void);

/**
 * @brief Flush UART rx Buffer
*/
void uart_data_flush();
