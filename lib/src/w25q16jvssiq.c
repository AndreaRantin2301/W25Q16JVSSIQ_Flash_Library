/*
* File: w25q16jvssiq.c
* Created On: 2026-11-24 at 11:30
* Author: Andrea Rantin
* @brief: Implementation file for w25q16jvssiq.h
*/

#include <w25q16jvssiq/w25q16jvssiq.h>
#include "w25q16jvssiq_private.h"
#include <stddef.h>
#include <string.h>

/**
* @brief Structure of type @ref W25Q16JVSSIQ_SpiConfig_Struct that contains all the needed
* SPI function pointers. This is filled in W25Q16JVSSIQ_Config_SpiFunctions.
* 
*/
static W25Q16JVSSIQ_SpiConfig_Struct spiConfig = {0};

/**
* @brief Internal configuration structure. This is of type @ref W25Q16JVSSIQ_Internal_Config
* and contains flags for internal state management of the library
*/
static W25Q16JVSSIQ_Internal_Config internalCfg = {0};

/**
* @brief Writes a single byte instruction to the flash(For example WRITE_ENABLE)
* 
* @param instruction Single byte instruction to write
* @param keepCsActive If true, keeps the CS pin active after this function instead of disabling it
* @return W25Q16JVSSIQ_Status This function can return the following values:
*   - W25Q16JVSSIQ_ERROR_WRITE_INSTRUCTION If there was a SPI error while writing the instruction
*   - W25Q16JVSSIQ_OK If everything completed successfully
*/
static W25Q16JVSSIQ_Status W25Q16JVSSIQ_Write_Instruction(uint8_t instruction, bool keepCsActive) {
    
    spiConfig.chipSelect_Fun(true);
    spiConfig.delay_Fun(1);

    W25Q16JVSSIQ_SpiStatus checkError = spiConfig.spiTransmit_Fun(&instruction, 1);
    if(checkError != W25Q16JVSSIQ_SPI_OK) {
        spiConfig.chipSelect_Fun(false);
        return W25Q16JVSSIQ_ERROR_WRITE_INSTRUCTION;
    }

    spiConfig.delay_Fun(1);
    if(!keepCsActive) {
        spiConfig.chipSelect_Fun(false);
    }
    return W25Q16JVSSIQ_OK;
}

/**
* @brief Reads a single byte register from the flash
* 
* @param reg Register to read
* @param readValue Pointer to the read byte
* @return W25Q16JVSSIQ_Status This function can return the following values:
*   - W25Q16JVSSIQ_ERROR_NULL_READ_VALUE If the provided pointer to the read byte was NULL
*   - W25Q16JVSSIQ_ERROR_WRITE_INSTRUCTION If there was an error while reading the register
*   - W25Q16JVSSIQ_ERROR_READ_REGISTER8 If there was an error while reading the register
*   - W25Q16JVSSIQ_OK If everything completed successfully
*/
static W25Q16JVSSIQ_Status W25Q16JVSSIQ_Read_Reg8(uint8_t reg, uint8_t *readValue) {

    if(readValue == NULL) return W25Q16JVSSIQ_ERROR_NULL_READ_VALUE;

    W25Q16JVSSIQ_Status checkError = W25Q16JVSSIQ_Write_Instruction(reg,true);
    if(checkError != W25Q16JVSSIQ_OK) return checkError;

    W25Q16JVSSIQ_SpiStatus spiCheckError = spiConfig.spiReceive_Fun(readValue,1);
    if(spiCheckError != W25Q16JVSSIQ_SPI_OK) {
        spiConfig.chipSelect_Fun(false);
        return W25Q16JVSSIQ_ERROR_READ_REGISTER8;
    }

    spiConfig.chipSelect_Fun(false);
    spiConfig.delay_Fun(1);

    return W25Q16JVSSIQ_OK;
}

/**
* @brief Polls one the status registers to check if a specific bit has the expected value. This goes on for an amount of time 
*   and if the bit never has the expected value in that time then a timeout error is returned
* 
* @param bitMsk Bitmask of the bit to check
* @param expectedValue Expected value of the bit(0 or 1)
* @param reg Status register to check. This is a value of @ref W25Q16JVSSIQ_StatusReg
* @param timeout Time in ms after wich the timeout error will be returned if the bit never had the expected value
* @return W25Q16JVSSIQ_Status This function can return the following values:
*   - W25Q16JVSSIQ_ERROR_STATUS_REG1_TIMEOUT If the bit never had the expected value and the timeout elapsed
*   - W25Q16JVSSIQ_OK If the bit had the expected value at some point before the timeout
*/
static W25Q16JVSSIQ_Status W25Q16JVSSIQ_PollStatusReg_Bit(uint32_t bitMsk, uint8_t expectedValue, W25Q16JVSSIQ_StatusReg reg, uint32_t timeout) {

    uint8_t statusReg = 0;
    uint32_t startTick = spiConfig.getTick_Fun();
    uint8_t bitValue = 0;

    do{
        W25Q16JVSSIQ_Status checkError = W25Q16JVSSIQ_Read_Reg8(reg,&statusReg);
        if(checkError != W25Q16JVSSIQ_OK) return checkError;
        uint32_t currentTick = spiConfig.getTick_Fun();
        if((currentTick - startTick) >= timeout) return W25Q16JVSSIQ_ERROR_STATUS_REG1_TIMEOUT;
        bitValue = (statusReg & bitMsk) != 0;
    }while((bitValue) != expectedValue);
    
    return W25Q16JVSSIQ_OK;
}

/**
* @brief Checks if a buffer contains all 0xFF. This is intended to be used specifically inside flash functions
* 
* @param pageBuffer Buffer to check
* @param nBytes Number of bytes to check
* @return true If the buffer contained all 0xFF
* @return false If the buffer did not contain only 0xFF(Or if the provided buffer was NULL)
*/
static bool W25Q16JVSSIQ_Check_PageBuffer_FF(uint8_t *pageBuffer, uint16_t nBytes) {

    if(pageBuffer == NULL) return false;

    for(uint16_t i = 0; i < nBytes; i++) {
        if(pageBuffer[i] != 0xFF) return false;
    }

    return true;
}

W25Q16JVSSIQ_Status W25Q16JVSSIQ_Config_SpiFunctions(const W25Q16JVSSIQ_SpiConfig_Struct * spiCfgStruct) {

    internalCfg.spiPtrInitialized = false;

    if(spiCfgStruct == NULL) return  W25Q16JVSSIQ_ERROR_NULL_SPI_CFG_STRUCT;

    if(spiCfgStruct->chipSelect_Fun == NULL) return  W25Q16JVSSIQ_ERROR_NULL_NULL_CS_FUN;
    if(spiCfgStruct->spiTransmit_Fun == NULL) return  W25Q16JVSSIQ_ERROR_NULL_TX_FUN;
    if(spiCfgStruct->spiReceive_Fun == NULL) return  W25Q16JVSSIQ_ERROR_NULL_RX_FUN;
    if(spiCfgStruct->delay_Fun == NULL) return  W25Q16JVSSIQ_ERROR_NULL_DELAY_FUN;
    if(spiCfgStruct->getTick_Fun == NULL) return W25Q16JVSSIQ_ERROR_NULL_GET_TICK_FUN;

    spiConfig.chipSelect_Fun = spiCfgStruct->chipSelect_Fun;
    spiConfig.spiTransmit_Fun = spiCfgStruct->spiTransmit_Fun;
    spiConfig.spiReceive_Fun = spiCfgStruct->spiReceive_Fun;
    spiConfig.delay_Fun = spiCfgStruct->delay_Fun;
    spiConfig.getTick_Fun = spiCfgStruct->getTick_Fun;

    internalCfg.spiPtrInitialized = true;

    return W25Q16JVSSIQ_OK;
}

W25Q16JVSSIQ_Status W25Q16JVSSIQ_Read_DeviceIdentification(W25Q16JVSSIQ_DeviceIdentification *deviceIdentificationStruct) {

    if(!internalCfg.spiPtrInitialized) return W25Q16JVSSIQ_ERROR_SPI_PTRS_NOT_INITIALIZED;

    if(deviceIdentificationStruct == NULL) return W25Q16JVSSIQ_ERROR_NULL_IDENTIFICATION_STRUCT;

    W25Q16JVSSIQ_Status checkError = W25Q16JVSSIQ_Write_Instruction(W25Q16JVSSIQ_CMD_READ_JEDEC_ID,true);
    if(checkError != W25Q16JVSSIQ_OK) return checkError;

    uint8_t readBuf[3] = {0};

    W25Q16JVSSIQ_SpiStatus spiCheckError = spiConfig.spiReceive_Fun(readBuf,3);
    if(spiCheckError != W25Q16JVSSIQ_SPI_OK) {
        spiConfig.chipSelect_Fun(false);
        return W25Q16JVSSIQ_ERROR_READ_JEDEC_ID;
    }

    deviceIdentificationStruct->jedecId = readBuf[0];
    deviceIdentificationStruct->memoryType = readBuf[1];
    deviceIdentificationStruct->capacity = readBuf[2];

    spiConfig.chipSelect_Fun(false);
    spiConfig.delay_Fun(1);

    return W25Q16JVSSIQ_OK;
}

W25Q16JVSSIQ_Status W25Q16JVSSIQ_Read_UniqueId(W25Q16JVSSIQ_UniqueId *uidStruct) {

    if(!internalCfg.spiPtrInitialized) return W25Q16JVSSIQ_ERROR_SPI_PTRS_NOT_INITIALIZED;

    if(uidStruct == NULL) return W25Q16JVSSIQ_ERROR_NULL_UID_STRUCT;

    uint8_t txBuf[5] = {0};

    txBuf[0] = W25Q16JVSSIQ_CMD_READ_UID;

    spiConfig.chipSelect_Fun(true);
    spiConfig.delay_Fun(1);

    W25Q16JVSSIQ_SpiStatus spiCheckError = spiConfig.spiTransmit_Fun(txBuf,5);
    if(spiCheckError != W25Q16JVSSIQ_SPI_OK) {
        spiConfig.chipSelect_Fun(false);
        return W25Q16JVSSIQ_ERROR_READ_UID;
    }

    spiCheckError = spiConfig.spiReceive_Fun(uidStruct->uid,8);
    if(spiCheckError != W25Q16JVSSIQ_SPI_OK) {
        spiConfig.chipSelect_Fun(false);
        return W25Q16JVSSIQ_ERROR_READ_UID;
    }

    spiConfig.chipSelect_Fun(false);
    spiConfig.delay_Fun(1);

    return W25Q16JVSSIQ_OK;
}

W25Q16JVSSIQ_Status W25Q16JVSSIQ_ResetChip(void) {

    if(!internalCfg.spiPtrInitialized) return W25Q16JVSSIQ_ERROR_SPI_PTRS_NOT_INITIALIZED;

    W25Q16JVSSIQ_Status checkError = W25Q16JVSSIQ_PollStatusReg_Bit(W25Q16JVSSIQ_STATUS_REG_1_BUSY_BIT,0,W25Q16JVSSIQ_STATUS_REG_1,W25Q16JVSSIQ_STATUS_REG1_POLL_TIMEOUT_SHORT_MS);
    if(checkError != W25Q16JVSSIQ_OK) return checkError;

    checkError = W25Q16JVSSIQ_PollStatusReg_Bit(W25Q16JVSSIQ_STATUS_REG_2_SUS_BIT,0,W25Q16JVSSIQ_STATUS_REG_2,W25Q16JVSSIQ_STATUS_REG1_POLL_TIMEOUT_SHORT_MS);
    if(checkError != W25Q16JVSSIQ_OK) return checkError;

    checkError = W25Q16JVSSIQ_Write_Instruction(W25Q16JVSSIQ_CMD_ENABLE_RST,false);
    if(checkError != W25Q16JVSSIQ_OK) return checkError;

    checkError = W25Q16JVSSIQ_Write_Instruction(W25Q16JVSSIQ_CMD_RESET_DEVICE,false);
    if(checkError != W25Q16JVSSIQ_OK) return checkError;

    return W25Q16JVSSIQ_OK;
}

W25Q16JVSSIQ_Status W25Q16JVSSIQ_EraseChip(void) {

    if(!internalCfg.spiPtrInitialized) return W25Q16JVSSIQ_ERROR_SPI_PTRS_NOT_INITIALIZED;
    
    W25Q16JVSSIQ_Status checkError =  W25Q16JVSSIQ_PollStatusReg_Bit(W25Q16JVSSIQ_STATUS_REG_1_BUSY_BIT,0,W25Q16JVSSIQ_STATUS_REG_1,W25Q16JVSSIQ_STATUS_REG1_POLL_TIMEOUT_SHORT_MS);
    if(checkError != W25Q16JVSSIQ_OK) return checkError;

    checkError = W25Q16JVSSIQ_PollStatusReg_Bit(W25Q16JVSSIQ_STATUS_REG_2_SUS_BIT,0,W25Q16JVSSIQ_STATUS_REG_2,W25Q16JVSSIQ_STATUS_REG1_POLL_TIMEOUT_SHORT_MS);
    if(checkError != W25Q16JVSSIQ_OK) return checkError;

    checkError = W25Q16JVSSIQ_Write_Instruction(W25Q16JVSSIQ_CMD_WRITE_ENABLE,false);
    if(checkError != W25Q16JVSSIQ_OK) return checkError;

    checkError = W25Q16JVSSIQ_PollStatusReg_Bit(W25Q16JVSSIQ_STATUS_REG1_WEL_BIT,1,W25Q16JVSSIQ_STATUS_REG_1,W25Q16JVSSIQ_STATUS_REG1_POLL_TIMEOUT_SHORT_MS);
    if(checkError != W25Q16JVSSIQ_OK) return checkError;

    checkError = W25Q16JVSSIQ_Write_Instruction(W25Q16JVSSIQ_CMD_ERASE_DEVICE,false);
    if(checkError != W25Q16JVSSIQ_OK) return checkError;

    checkError = W25Q16JVSSIQ_PollStatusReg_Bit(W25Q16JVSSIQ_STATUS_REG_1_BUSY_BIT,0,W25Q16JVSSIQ_STATUS_REG_1,W25Q16JVSSIQ_STATUS_REG1_POLL_TIMEOUT_LONG_MS);
    if(checkError != W25Q16JVSSIQ_OK) return checkError;

    checkError = W25Q16JVSSIQ_PollStatusReg_Bit(W25Q16JVSSIQ_STATUS_REG1_WEL_BIT,0,W25Q16JVSSIQ_STATUS_REG_1,W25Q16JVSSIQ_STATUS_REG1_POLL_TIMEOUT_SHORT_MS);
    if(checkError != W25Q16JVSSIQ_OK) return checkError;

    return W25Q16JVSSIQ_OK;
}

W25Q16JVSSIQ_Status W25Q16JVSSIQ_ReadData(uint32_t readAddr, uint8_t *readData, uint16_t len) {

    if(!internalCfg.spiPtrInitialized) return W25Q16JVSSIQ_ERROR_SPI_PTRS_NOT_INITIALIZED;

    if(readData == NULL) return W25Q16JVSSIQ_ERROR_NULL_READ_DATA;

    if(readAddr > W25Q16JVSSIQ_END_ADDRESS) return W25Q16JVSSIQ_ERROR_ADDR_OUT_OF_BOUNDS;

    /*
        Avoid overflow with subtraction instead of checking readAddr + len.
        Also allow reading 1 byte when i am exactly at end address
    */
    if(((W25Q16JVSSIQ_END_ADDRESS-readAddr)+1) < len) return W25Q16JVSSIQ_ERROR_ADDR_OUT_OF_BOUNDS;

    W25Q16JVSSIQ_Status checkError = W25Q16JVSSIQ_PollStatusReg_Bit(W25Q16JVSSIQ_STATUS_REG_1_BUSY_BIT,0,W25Q16JVSSIQ_STATUS_REG_1,W25Q16JVSSIQ_STATUS_REG1_POLL_TIMEOUT_SHORT_MS);
    if(checkError != W25Q16JVSSIQ_OK) return checkError;

    uint32_t maskedAddr = readAddr & 0xFFFFFF;

    uint8_t txBuf[4] = {0};

    txBuf[0] = W25Q16JVSSIQ_CMD_READ_DATA;
    txBuf[1] = (maskedAddr >> 16) & 0xFF;
    txBuf[2] = (maskedAddr >> 8) & 0xFF;
    txBuf[3] = maskedAddr & 0xFF;
    
    spiConfig.chipSelect_Fun(true);
    spiConfig.delay_Fun(1);

    W25Q16JVSSIQ_SpiStatus spiCheckError = spiConfig.spiTransmit_Fun(txBuf,4);
    if(spiCheckError != W25Q16JVSSIQ_SPI_OK) {
        spiConfig.chipSelect_Fun(false);
        return W25Q16JVSSIQ_ERROR_READ_DATA;
    }

    spiCheckError = spiConfig.spiReceive_Fun(readData,len);
    if(spiCheckError != W25Q16JVSSIQ_SPI_OK) {
        spiConfig.chipSelect_Fun(false);
        return W25Q16JVSSIQ_ERROR_READ_DATA;
    }

    spiConfig.chipSelect_Fun(false);
    spiConfig.delay_Fun(1);

    return W25Q16JVSSIQ_OK;
}

W25Q16JVSSIQ_Status W25Q16JVSSIQ_WriteData(uint32_t writeAddr, uint8_t *writeData, uint16_t len) {

    if(!internalCfg.spiPtrInitialized) return W25Q16JVSSIQ_ERROR_SPI_PTRS_NOT_INITIALIZED;

    if(writeData == NULL) return W25Q16JVSSIQ_ERROR_NULL_WRITE_DATA;

    if(writeAddr > W25Q16JVSSIQ_END_ADDRESS) return W25Q16JVSSIQ_ERROR_ADDR_OUT_OF_BOUNDS;
    
    //The W25Q16JVSSIQ requires at least 1 byte for a page program, so no sense to allow len = 0
    if(len == 0) return W25Q16JVSSIQ_ERROR_INVALID_WRITE_LEN;

    /*
        Avoid overflow with subtraction instead of checking writeAddr + len.
        Also allow writing 1 byte when i am exactly at end address
    */
    if(((W25Q16JVSSIQ_END_ADDRESS-writeAddr)+1) < len) return W25Q16JVSSIQ_ERROR_ADDR_OUT_OF_BOUNDS;
    
    uint16_t totalLenToWrite = len;
    uint32_t address = writeAddr;
    uint16_t bytesWritten = 0;

    /*
        I use this to read into it to check if the page i need to write into does not already have some parts(if not all the page)
        written. So it can be max 256 bytes to check at once
    */
    uint8_t readPageBuf[W25Q16JVSSIQ_PAGE_SIZE] = {0};
   
   /*
        This is used to send the page program command along with the bytes to write, hence the +4(page program cmd + 3 bytes of masked addr)
   */
    uint8_t writePageBuf[W25Q16JVSSIQ_PAGE_SIZE+4] = {0};

    W25Q16JVSSIQ_Status checkError = W25Q16JVSSIQ_OK;
    W25Q16JVSSIQ_SpiStatus spiCheckError = W25Q16JVSSIQ_SPI_OK;

    checkError = W25Q16JVSSIQ_PollStatusReg_Bit(W25Q16JVSSIQ_STATUS_REG_1_BUSY_BIT,0,W25Q16JVSSIQ_STATUS_REG_1,W25Q16JVSSIQ_STATUS_REG1_POLL_TIMEOUT_SHORT_MS);
    if(checkError != W25Q16JVSSIQ_OK) return checkError;

    /*
        This probably takes a shit ton of time as for every chunk i check if the parts of the current page i need to write are empty and then write into it. That's
        for EVERY SINGLE chunk, but at least the user has absolute certainty that this goes in error for any "bad" usage
    */
    while(totalLenToWrite > 0) {
        uint32_t pageOffset = (address % W25Q16JVSSIQ_PAGE_SIZE);
        uint16_t remainingPageBytes = (W25Q16JVSSIQ_PAGE_SIZE - (uint16_t) pageOffset);

        /*
            If i need to write less bytes than are available in the page we are cool :D,
            if not assing the current chunk size to the max available and i will have to manage chunking :(
        */
        uint16_t chunkSize = 0;
        if(totalLenToWrite < remainingPageBytes) {
            chunkSize = totalLenToWrite;
        }else {
            chunkSize = remainingPageBytes;
        }

        uint32_t maskedAddr = address & 0xFFFFFF;

        uint8_t readCmdBuf[4] = {0};

        readCmdBuf[0] = W25Q16JVSSIQ_CMD_READ_DATA;
        readCmdBuf[1] = (maskedAddr >> 16) & 0xFF;
        readCmdBuf[2] = (maskedAddr >> 8) & 0xFF;
        readCmdBuf[3] = maskedAddr & 0xFF;

        spiConfig.chipSelect_Fun(true);
        spiConfig.delay_Fun(1);

        spiCheckError = spiConfig.spiTransmit_Fun(readCmdBuf,4);
        if(spiCheckError != W25Q16JVSSIQ_SPI_OK) {
            spiConfig.chipSelect_Fun(false);
            return W25Q16JVSSIQ_ERROR_READ_DATA;
        }

        spiCheckError = spiConfig.spiReceive_Fun(readPageBuf,chunkSize);
        if(spiCheckError != W25Q16JVSSIQ_SPI_OK) {
            spiConfig.chipSelect_Fun(false);
            return W25Q16JVSSIQ_ERROR_READ_DATA;
        }

        spiConfig.chipSelect_Fun(false);
        spiConfig.delay_Fun(1);

        //Check if all the addresses i need to write into are clear
        if(!W25Q16JVSSIQ_Check_PageBuffer_FF(readPageBuf,chunkSize)) return W25Q16JVSSIQ_ERROR_WOULD_OVERWRITE;

        checkError = W25Q16JVSSIQ_Write_Instruction(W25Q16JVSSIQ_CMD_WRITE_ENABLE,false);
        if(checkError != W25Q16JVSSIQ_OK) return checkError;

        checkError = W25Q16JVSSIQ_PollStatusReg_Bit(W25Q16JVSSIQ_STATUS_REG1_WEL_BIT,1,W25Q16JVSSIQ_STATUS_REG_1,W25Q16JVSSIQ_STATUS_REG1_POLL_TIMEOUT_SHORT_MS);
        if(checkError != W25Q16JVSSIQ_OK) return checkError;

        writePageBuf[0] = W25Q16JVSSIQ_CMD_PAGE_PROGRAM;
        writePageBuf[1] = (maskedAddr >> 16) & 0xFF;
        writePageBuf[2] = (maskedAddr >> 8) & 0xFF;
        writePageBuf[3] = maskedAddr & 0xFF;

        memcpy(writePageBuf+4,&writeData[bytesWritten],chunkSize);

        spiConfig.chipSelect_Fun(true);
        spiConfig.delay_Fun(1);

        spiCheckError = spiConfig.spiTransmit_Fun(writePageBuf,chunkSize+4);
        if(spiCheckError != W25Q16JVSSIQ_SPI_OK) {
            spiConfig.chipSelect_Fun(false);
            return W25Q16JVSSIQ_ERROR_PAGE_WRITE;
        }

        address += chunkSize;
		bytesWritten += chunkSize;
		totalLenToWrite -= chunkSize;

        spiConfig.chipSelect_Fun(false);
        
        checkError = W25Q16JVSSIQ_PollStatusReg_Bit(W25Q16JVSSIQ_STATUS_REG_1_BUSY_BIT,0,W25Q16JVSSIQ_STATUS_REG_1,W25Q16JVSSIQ_STATUS_REG1_POLL_TIMEOUT_SHORT_MS);
        if(checkError != W25Q16JVSSIQ_OK) return checkError;

    }

    return  W25Q16JVSSIQ_OK;
}