/*
* File: w25q16jvssiq.h
* Created On: 2026-11-24 at 11:29
* Author: Andrea Rantin
* @brief: This file contains the public API of the flash library. It contains the functionalities:
*   - W25Q16JVSSIQ_Config_SpiFunctions Configures all the needed function pointers for the library
*   - W25Q16JVSSIQ_Read_DeviceIdentification Reads the device identification from the flash
*   - W25Q16JVSSIQ_Read_UniqueId Reads the UID from the flash
*   - W25Q16JVSSIQ_ResetChip Resets the flash
*   - W25Q16JVSSIQ_EraseChip Clears the flash completely
*   - W25Q16JVSSIQ_ReadData Reads data from the flash
*   - W25Q16JVSSIQ_WriteData Writes data to the flash
*/

#ifndef W25Q16JVSSIQ_H
#define W25Q16JVSSIQ_H

#include "w25q16jvssiq_types.h"
#include <w25q16jvssiq/w25q16jvssiq_types.h>

/**
* @brief Sets all the SPI functions needed by the library from the provided structure.
*
* @param spiCfgStruct Structure containing the pointers to all SPI functions. This function MUST be called before
* any other function from this library to ensure a correct behaviour
* @return W25Q16JVSSIQ_Status This function can return the following values:
*   - W25Q16JVSSIQ_ERROR_NULL_SPI_CFG_STRUCT If the provided spiCfgStruct is NULL
*   - W25Q16JVSSIQ_ERROR_NULL_NULL_CS_FUN If the provided chipSelect_Fun from the structure is NULL
*   - W25Q16JVSSIQ_ERROR_NULL_TX_FUN If the provided spiTransmit_Fun from the structure is NULL
*   - W25Q16JVSSIQ_ERROR_NULL_RX_FUN If the provided spiReceive_Fun from the structure is NULL
*   - W25Q16JVSSIQ_ERROR_NULL_DELAY_FUN If the provided delay_Fun from the structure is NULL
*   - W25Q16JVSSIQ_OK If everything was successful
* @note It is the user's responsibility to make sure that the functions that he passes with the struct are correct for
* controlling the CS and Writing/Reading to/from the SPI, the library can only check the return code of those functions(Wich is of 
* type @ref W25Q16JVSSIQ_SpiStatus) to check if the function completed correctly.
*/
W25Q16JVSSIQ_Status W25Q16JVSSIQ_Config_SpiFunctions(const W25Q16JVSSIQ_SpiConfig_Struct * spiCfgStruct);

/**
* @brief Reads the manufacturer(Jedec) and device identification id from the flash
* 
* @param deviceIdentificationStruct Pointer to a @ref W25Q16JVSSIQ_DeviceIdentification structure that will be filled with the
* read data
* @return W25Q16JVSSIQ_Status This function can return the following values:
*   - W25Q16JVSSIQ_ERROR_SPI_PTRS_NOT_INITIALIZED If a @ref W25Q16JVSSIQ_Config_SpiFunctions was never called before to
*   configure the spi pointers needed by the library
*   - W25Q16JVSSIQ_ERROR_NULL_IDENTIFICATION_STRUCT If the provided pointer to the structure is NULL
*   - W25Q16JVSSIQ_ERROR_WRITE_INSTRUCTION If there was a SPI error while writing to the flash
*   - W25Q16JVSSIQ_ERROR_READ_JEDEC_ID If there was a SPI error while reading from the flash
*   - W25Q16JVSSIQ_OK If everything completed successfully
*/
W25Q16JVSSIQ_Status W25Q16JVSSIQ_Read_DeviceIdentification(W25Q16JVSSIQ_DeviceIdentification *deviceIdentificationStruct);

/**
* @brief Reads the device unique id from the flash
* 
* @param uidStruct Pointer to a @ref W25Q16JVSSIQ_UniqueId structure that will be filled with the read uid

* @return W25Q16JVSSIQ_Status This function can return the following values:
*   - W25Q16JVSSIQ_ERROR_SPI_PTRS_NOT_INITIALIZED If a @ref W25Q16JVSSIQ_Config_SpiFunctions was never called before to
*   configure the spi pointers needed by the library
*   - W25Q16JVSSIQ_ERROR_NULL_UID_STRUCT If the provided pointer to the structure is NULL
*   - W25Q16JVSSIQ_ERROR_READ_UID If there was a SPI error while reading the uid
*   - W25Q16JVSSIQ_OK If everything completed successfully
*/
W25Q16JVSSIQ_Status W25Q16JVSSIQ_Read_UniqueId(W25Q16JVSSIQ_UniqueId *uidStruct);

/**
* @brief Performs a software reset of the flash chip
*
* @note That a software reset requires the flash to not be BUSY or SUSPENDED before invoking the reset operation.
* this functions checks for that, but it's always advised to make sure that the reset operation is not invoked during writes/erases
* or other operations
* 
* @return W25Q16JVSSIQ_Status This function can return the following values
*   - W25Q16JVSSIQ_ERROR_SPI_PTRS_NOT_INITIALIZED If a @ref W25Q16JVSSIQ_Config_SpiFunctions was never called before to
*   configure the spi pointers needed by the library
*   - W25Q16JVSSIQ_ERROR_NULL_READ_VALUE If there was a problem while reading the status register(This error should never actually happen)
*   - W25Q16JVSSIQ_ERROR_WRITE_INSTRUCTION If there was a problem while sending the ENABLE_RESET or RESET instruction
*   - W25Q16JVSSIQ_ERROR_READ_REGISTER8 If there was a problem while reading the status register
*   - W25Q16JVSSIQ_ERROR_STATUS_REG1_TIMEOUT If the flash was either BUSY or SUSPENDED
*   - W25Q16JVSSIQ_OK If everything completed correctly
*/
W25Q16JVSSIQ_Status W25Q16JVSSIQ_ResetChip(void);

/**
* @brief Completely clears the flash chip from any data
*
* @note That this can take up to a few seconds
* 
* @return W25Q16JVSSIQ_Status This function can return the following values:
*   - W25Q16JVSSIQ_ERROR_SPI_PTRS_NOT_INITIALIZED If a @ref W25Q16JVSSIQ_Config_SpiFunctions was never called before to
*   configure the spi pointers needed by the library
*   - W25Q16JVSSIQ_ERROR_STATUS_REG1_TIMEOUT If the flash could not setup some flash correctly
*   - W25Q16JVSSIQ_ERROR_WRITE_INSTRUCTION If there was a problem while sending the WRITE_ENABLE or ERASE_DEVICE instruction
*   - W25Q16JVSSIQ_OK If everything completed correctly
*/
W25Q16JVSSIQ_Status W25Q16JVSSIQ_EraseChip(void);

/**
* @brief Reads an amount of data from the flash chip
* 
* @param readAddr Start address where to read
* @param readData Pointer to the read data
* @param len Number of bytes to read
* @return W25Q16JVSSIQ_Status This function can return the following values:
*    - W25Q16JVSSIQ_ERROR_SPI_PTRS_NOT_INITIALIZED If a @ref W25Q16JVSSIQ_Config_SpiFunctions was never called before to
*   configure the spi pointers needed by the library
*   - W25Q16JVSSIQ_ERROR_NULL_READ_DATA If the provided pointer to the read data is NULL
*   - W25Q16JVSSIQ_ERROR_ADDR_OUT_OF_BOUNDS If the address where to read is outside the flash bounds(Or if the read
*   starts from a valid address but after n bytes it would end up out of bounds)
*   - W25Q16JVSSIQ_ERROR_STATUS_REG1_TIMEOUT If the flash was BUSY
*   - W25Q16JVSSIQ_ERROR_READ_DATA If there was an error while sending the READ_DATA cmd to the flash or there was an error
*   while reading data from the flash
*   - W25Q16JVSSIQ_OK If everything completed correctly
*/
W25Q16JVSSIQ_Status W25Q16JVSSIQ_ReadData(uint32_t readAddr, uint8_t *readData, uint16_t len);

/**
* @brief Writes an amount of data on the flash
* 
* @param writeAddr Start address where to write
* @param writeData Pointer to the data to write
* @param len Number of bytes to write
* @return W25Q16JVSSIQ_Status This function can return the following values:
*   - W25Q16JVSSIQ_ERROR_SPI_PTRS_NOT_INITIALIZED If a @ref W25Q16JVSSIQ_Config_SpiFunctions was never called before to
*   configure the spi pointers needed by the library
*   - W25Q16JVSSIQ_ERROR_NULL_WRITE_DATA If the provided pointer to the data to write is NULL
*   - W25Q16JVSSIQ_ERROR_ADDR_OUT_OF_BOUNDS If the address where to write is outside the flash bounds(Or if the write
*   starts from a valid address but after n bytes it would end up out of bounds)
*   - W25Q16JVSSIQ_ERROR_INVALID_WRITE_LEN If a len of 0 is provided(Invalid as per datasheet)
*   - W25Q16JVSSIQ_ERROR_STATUS_REG1_TIMEOUT If the flash was BUSY(Either before writing or didn't turn back to BUSY=0 after writing) or the WEL bit was never set
*   - W25Q16JVSSIQ_ERROR_READ_DATA If there was an error while reading the flash before writing(To check if the space is actually cleared)
*   - W25Q16JVSSIQ_ERROR_WOULD_OVERWRITE If the space where the write would take place is not cleared
*   - W25Q16JVSSIQ_ERROR_WRITE_INSTRUCTION If there was a problem while sending the WRITE_ENABLE instruction
*   - W25Q16JVSSIQ_ERROR_PAGE_WRITE If there was an error while writing the data
*   - W25Q16JVSSIQ_OK If everything completed correctly
*/
W25Q16JVSSIQ_Status W25Q16JVSSIQ_WriteData(uint32_t writeAddr, uint8_t *writeData, uint16_t len);

#endif /* W25Q16JVSSIQ_H */
