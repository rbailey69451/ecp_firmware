/*
 * EEPROM.c
 *
 *  Created on: Jul 26, 2019
 *      Author: jcrannell-ash
 */

#include <stdbool.h>
#include <string.h>
#include "EEPROM.h"
#include "flash_driver.h"
#include "flash1.h"
#include "ECP_UDS.h" // DiagnosticSessionTypes

/* Private Variables */
EEPROMData_t EEPROMData;
flash_ssd_config_t flashSSDConfig;


/* Function declarations */
void readEEPROM();
void writeEEPROM();
void setDefaults();
void readOnlyVersionAndSize();

/* Function implementations */

int EEPROM_init()
{
	setDefaults();
	readOnlyVersionAndSize();

	readEEPROM();
	EEPROMData.dataStruct.EEPromSize = SIZE_OF_EEPROM_DATA;
	EEPROMData.dataStruct.EEPromVersion = EEPROM_VERSION;

	if(SIZE_OF_EEPROM_DATA != sizeof(EEPROMData.dataStruct))
	{
		return STATUS_EEE_ERROR_DATA_NOT_FOUND;
	}
	return STATUS_SUCCESS;
}

/**
 * Access function for getting the "FalseAccessAttempts" variable
 * which is stored in the EEPROM.
 *
 * @return current value of the variables in NVM.
 */
bool EEPROM_GetFalseAccessAttempt()
{
	return (bool)EEPROMData.dataStruct.Security_FalseAccessAttempt;
}

/**
 * Access function for storing the "FalseAccessAttempts" variable
 * which is stored in the EEPROM/NVM.
 *
 * @param input - The input value to be stored in NVM.
 */
void EEPROM_SetFlaseAccessAttempt(bool input)
{
	EEPROMData.dataStruct.Security_FalseAccessAttempt = (uint8_t)input;
	writeEEPROM();
}

/**
 * Access function for getting some extra randomness for
 * rand() seed value.
 *
 * @return The extra seed value
 */
int EEPROM_GetExtraSeedValueForRand()
{
	return (int)EEPROMData.dataStruct.Security_ExtraSeedValueForRand;
}

/**
 * Set the extra random seed value for rand
 *
 * @param value to write.
 */
void EEPROM_SetExtraSeedValueForRand(int value)
{
	EEPROMData.dataStruct.Security_ExtraSeedValueForRand = (uint32_t)value;
	writeEEPROM();
}

/**
 * get the Solenoid Map from the EEPROM
 *
 * @param solenoidMap this is the output value for the solenoid map.
 */
void EEPROM_GetSolenoidMap(uint8_t* solenoidMap)
{
	memcpy(solenoidMap, EEPROMData.dataStruct.solenoidMap, SOLENOID_MAP_SIZE);
}

/**
 * Set the solenoid map to EEPROM
 *
 * @param solenoidMap This is the input for the
 * storing data in the EEPROM.
 */
void EEPROM_SetSolenoidMap(uint8_t* solenoidMap)
{
	memcpy(EEPROMData.dataStruct.solenoidMap, solenoidMap, SOLENOID_MAP_SIZE);
	writeEEPROM();
}

/**
 * get the nmTiming Map from the EEPROM
 *
 * @param nmTiming this is the output value for the nmTiming map.
 */
void EEPROM_GetNmTiming(uint8_t* nmTiming)
{
	memcpy(nmTiming, EEPROMData.dataStruct.uds_nmTiming, TIMING_SIZE);
}

/**
 * Set the nmTiming map to EEPROM
 *
 * @param nmTiming This is the input for the
 * storing data in the EEPROM.
 */
void EEPROM_SetNmTiming(uint8_t* nmTiming)
{
	memcpy(EEPROMData.dataStruct.uds_nmTiming, nmTiming, TIMING_SIZE);
	writeEEPROM();
}


/**
 * Get the session control
 *
 *
 * @return The extra seed value
 */
DiagnosticSessionTypes EEPROM_GetSessionControl()
{
	return EEPROMData.dataStruct.SessionControl;
}

/**
 * Set the session control
 *
 * @param value to write.
 */
void EEPROM_SetSessionControl(DiagnosticSessionTypes value)
{
	EEPROMData.dataStruct.SessionControl = value;
	writeEEPROM();
}

/**
 * Get the Status Information
 *
 *
 * @return The extra seed value
 */
uint8_t EEPROM_GetLogicalBlock1_StatusInformation()
{
	return EEPROMData.dataStruct.FingerPrint[1].statusInformation;
}

/**
 * Set the Status Information
 *
 * @param value to write.
 */
void EEPROM_SetLogicalBlock1_StatusInformation(uint8_t value)
{
	EEPROMData.dataStruct.FingerPrint[1].statusInformation = value;
	writeEEPROM();
}

int EEPROM_SetFingerPrint(uint8_t logicalBlock, uint8_t * fingerPrint)
{
	int status = STATUS_SUCCESS;
	if(logicalBlock >= 0 && logicalBlock < NUMBER_OF_LOGICAL_BLOCKS)
	{
		//Software Mismatch and Hardware Mismatch
		EEPROMData.dataStruct.FingerPrint[logicalBlock].statusInformation = 5;
		memcpy(&EEPROMData.dataStruct.FingerPrint[logicalBlock].fingerPrint, fingerPrint, sizeof(FingerPrint_t));
		writeEEPROM();
	}
	else
	{
		status = STATUS_UNSUPPORTED;
	}

	return status;
}

/**
 * Get the status information and finger print of all
 * logical blocks. Make sure the fingerPrintsOut is
 * large enough to hold all data.
 *
 * sizeof(LogicalBlockStatus_t)*NUMBER_OF_LOGICAL_BLOCKS
 */
void EEPROM_GetFingerPrints(uint8_t * fingerPrintsOut)
{
	memcpy(fingerPrintsOut,EEPROMData.dataStruct.FingerPrint, sizeof(LogicalBlockStatus_t)*NUMBER_OF_LOGICAL_BLOCKS);
}

/* Private Function implementations */

/**
 * Read the structure of the EEPROM at the location.
 *
 * Private function, stores the data in private variable
 */
void readEEPROM()
{
	FLASH_DRV_Init(&Flash1_InitConfig0, &flashSSDConfig);
	int address = flashSSDConfig.EERAMBase;
	if(EEPROMData.dataStruct.EEPromSize != 0xFFFF)
	{
		memcpy(EEPROMData.packedData,(void *)address,sizeof(EEPROMData.dataStruct.EEPromSize));
	}
}

/**
 * Write the private struct for the EEPROM into
 * the non-volatile memeory address.
 */
void writeEEPROM()
{
	int address = flashSSDConfig.EERAMBase;
	int ret;
	FLASH_DRV_Init(&Flash1_InitConfig0, &flashSSDConfig);
    ret = FLASH_DRV_EEEWrite(&flashSSDConfig, address, sizeof(EEPROMData_t), EEPROMData.packedData);
    DEV_ASSERT(STATUS_SUCCESS == ret);
}

void setDefaults()
{
	EEPROMData.dataStruct.EEPromVersion = 0;
	EEPROMData.dataStruct.EEPromSize = 0;
	memset(EEPROMData.dataStruct.solenoidMap, 0, SOLENOID_MAP_SIZE);
	memset(EEPROMData.dataStruct.uds_nmTiming, 0, TIMING_SIZE);
	EEPROMData.dataStruct.Security_FalseAccessAttempt = false;
	EEPROMData.dataStruct.Security_ExtraSeedValueForRand = 0;
	EEPROMData.dataStruct.SessionControl = DefaultSession;
	memset(&EEPROMData.dataStruct.FingerPrint, 0,sizeof(LogicalBlockStatus_t)*NUMBER_OF_LOGICAL_BLOCKS);
	EEPROMData.dataStruct.FingerPrint[0].statusInformation = 5;
	EEPROMData.dataStruct.FingerPrint[1].statusInformation = 5;
	EEPROMData.dataStruct.ReprogrammingAttemptCounter = 0;
	EEPROMData.dataStruct.HistoricalInterrogationRecord = 0;
	EEPROMData.dataStruct.VINOdometerCounter =0;
	EEPROMData.dataStruct.VINOdometerCounterLimit =0;
	EEPROMData.dataStruct.ConfigurationWriteCounter =0;
	EEPROMData.dataStruct.AdjustBlockSizeandSTminParameter =0;
	EEPROMData.dataStruct.CompatibilityList =0;
	EEPROMData.dataStruct.ActiveDiagnosticInformation =0;
	EEPROMData.dataStruct.ECUConfiguration =0;
	EEPROMData.dataStruct.DiagnosticSpecificationInformation =0;
	memset(EEPROMData.dataStruct.ECUSerialNumber,0, SERIAL_NUMBER_SIZE);
}

void readOnlyVersionAndSize()
{

	FLASH_DRV_Init(&Flash1_InitConfig0, &flashSSDConfig);
	int address = flashSSDConfig.EERAMBase;
	memcpy(EEPROMData.packedData,(void *)address,VERSION_AND_SIZE_SIZE);
}
