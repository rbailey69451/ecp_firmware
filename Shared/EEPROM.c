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

/* Private Variables */
EEPROMData_t EEPROMData;
flash_ssd_config_t flashSSDConfig;


/* Function declarations */
void readEEPROM();
void writeEEPROM();

/* Function implementations */

void EEPROM_init()
{
	readEEPROM();
}


/**
 * Access function for getting the "FalseAccessAttempts" variable
 * which is stored in the EEPROM.
 *
 * @return current value of the variables in NVM.
 */
bool EEPROM_GetFalseAccessAttempt()
{
	return EEPROMData.dataStruct.Security_FalseAccessAttempt;
}

/**
 * Access function for storing the "FalseAccessAttempts" variable
 * which is stored in the EEPROM/NVM.
 *
 * @param input - The input value to be stored in NVM.
 */
void EEPROM_SetFlaseAccessAttempt(bool input)
{
	EEPROMData.dataStruct.Security_FalseAccessAttempt = input;
	writeEEPROM();
}


int EEPROM_GetExtraSeedValueForRand()
{
	return EEPROMData.dataStruct.Security_ExtraSeedValueForRand;
}

void EEPROM_SetExtraSeedValueForRand(int value)
{
	EEPROMData.dataStruct.Security_ExtraSeedValueForRand = value;
	writeEEPROM();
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
	memcpy(EEPROMData.packedData,(void *)address,sizeof(EEPROMData_t));
}

/**
 * Write the private struct for the EEPROM into
 * the non-volatile memeory address.
 */
void writeEEPROM()
{
	int address = flashSSDConfig.EERAMBase;
	FLASH_DRV_Init(&Flash1_InitConfig0, &flashSSDConfig);
    FLASH_DRV_EEEWrite(&flashSSDConfig, address, sizeof(EEPROMData_t), EEPROMData.packedData);
}
