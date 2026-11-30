/*
* File: w25q16jvssiq_private.h
* Created On: 2026-11-25 at 14:35
* Author: Andrea Rantin
* @brief: This file contains definitions and types used internally by the flash library. It contains the following definitions:
*   - W25Q16JVSSIQ_Internal_Config Internal configuration structure ì
*   - Various command definitions
*   - Timeout values for polling the status registers
*   - W25Q16JVSSIQ_StatusReg Enum representing the 3 status registers of the flash
*   - Bitmasks for specific bits of the status register
*   - Addressing and size definitions
*/

#ifndef W25Q16JVSSIQ_PRIVATE_H
#define W25Q16JVSSIQ_PRIVATE_H

#include <stdbool.h>

/**
* @brief Internal configuration structure used by @ref w25q16jvssiq.c
* This contains flags needed internally to keep track or state
*/
typedef struct {
    bool spiPtrInitialized; /*<! Flag that indicates wheter a successful configuration of SPI pointers was performed since startup */
}W25Q16JVSSIQ_Internal_Config;

/**
* @brief Definitions for commands handled by the flash chip as per the datasheet
* 
*/
#define W25Q16JVSSIQ_CMD_READ_JEDEC_ID  0x9F
#define W25Q16JVSSIQ_CMD_READ_UID       0x4B
#define W25Q16JVSSIQ_CMD_READ_STATUS_REG_1   0x01
#define W25Q16JVSSIQ_CMD_READ_STATUS_REG_2   0x31
#define W25Q16JVSSIQ_CMD_ENABLE_RST          0x66
#define W25Q16JVSSIQ_CMD_RESET_DEVICE        0x99
#define W25Q16JVSSIQ_CMD_ERASE_DEVICE        0x60
#define W25Q16JVSSIQ_CMD_WRITE_ENABLE        0x06
#define W25Q16JVSSIQ_CMD_READ_DATA           0x03
#define W25Q16JVSSIQ_CMD_PAGE_PROGRAM        0x02

/**
* @brief Time in milliseconds that a read for the status register checks for a specific bit. If the bit is still wrong
* after this time, then a timeout error will be returned
* 
*/
#define W25Q16JVSSIQ_STATUS_REG1_POLL_TIMEOUT_SHORT_MS    100
#define W25Q16JVSSIQ_STATUS_REG1_POLL_TIMEOUT_LONG_MS     25000  

/**
* @brief Addresses/Commands for all "parts" of the status register
* 
*/
typedef enum {
    W25Q16JVSSIQ_STATUS_REG_1 = 0x05,
    W25Q16JVSSIQ_STATUS_REG_2 = 0x35,
    W25Q16JVSSIQ_STATUS_REG_3 = 0x15,
}W25Q16JVSSIQ_StatusReg;

/**
* @brief Bitmasks for specific bits of the status register
* 
*/
#define W25Q16JVSSIQ_STATUS_REG_1_BUSY_BIT  (0x01 << 0)
#define W25Q16JVSSIQ_STATUS_REG_2_SUS_BIT   (0x01 << 7) //Bit 15 of status register is basically bit 7 of register read with command
#define W25Q16JVSSIQ_STATUS_REG1_WEL_BIT    (0x01 << 1)

/**
* @brief Addressing and size definitions for the flash chip(As per datasheet)
* 
*/
#define W25Q16JVSSIQ_START_ADDRESS  0
#define W25Q16JVSSIQ_END_ADDRESS    0x1FFFFF
#define W25Q16JVSSIQ_PAGE_SIZE      256

#endif /* W25Q16JVSSIQ_PRIVATE_H */
