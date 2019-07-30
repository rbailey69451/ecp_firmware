/*
 * bootloader_EEPROM.c
 *
 *  Created on: Jul 26, 2019
 *      Author: jcrannell-ash
 */

#include <stdbool.h>
#include <string.h>
#include "bootloaderEEPROM.h"
#include "flash_driver.h"
#include "flash1.h"

/* Private Variables */
bool haveWePerformedTheInitialRead = false;
bootloaderEEPROMData_t bootloaderEEPROMData;
flash_ssd_config_t flashSSDConfig;


/* Function declarations */
void readBootloaderEEPROM();
void writeBootloaderEEPROM();

/* Function implementations */

/**
 * Access function for getting the "FalseAccessAttempts" variable
 * which is stored in the EEPROM.
 *
 * @return current value of the variables in NVM.
 */
bool bootloaderEEPROM_GetFalseAccessAttempt()
{
	if(haveWePerformedTheInitialRead == false)
	{
		readBootloaderEEPROM();
	}
	return bootloaderEEPROMData.dataStruct.Security_FalseAccessAttempt;
}

/**
 * Access function for storing the "FalseAccessAttempts" variable
 * which is stored in the EEPROM/NVM.
 *
 * @param input - The input value to be stored in NVM.
 */
void bootloaderEEPROM_SetFlaseAccessAttempt(bool input)
{
	if(haveWePerformedTheInitialRead == false)
	{
		readBootloaderEEPROM();
	}
	bootloaderEEPROMData.dataStruct.Security_FalseAccessAttempt = input;

	writeBootloaderEEPROM();
}


int bootloaderEEPROM_GetExtraSeedValueForRand()
{
	if(haveWePerformedTheInitialRead == false)
	{
		readBootloaderEEPROM();
	}

	return bootloaderEEPROMData.dataStruct.Security_ExtraSeedValueForRand;
}

void bootloaderEEPROM_SetExtraSeedValueForRand(int value)
{
	if(haveWePerformedTheInitialRead == false)
	{
		readBootloaderEEPROM();
	}

	bootloaderEEPROMData.dataStruct.Security_ExtraSeedValueForRand = value;

	writeBootloaderEEPROM();
}


/* Private Function implementations */

/**
 * Read the structure of the EEPROM at the location of the bootloaders information.
 *
 * Private function, stores the data in private variable
 */
void readBootloaderEEPROM()
{
	FLASH_DRV_Init(&Flash1_InitConfig0, &flashSSDConfig);
	int address = flashSSDConfig.EERAMBase + EEPROM_BOOTLOADER_OFFSET;
	memcpy(bootloaderEEPROMData.packedData,(void *)address,sizeof(bootloaderEEPROMData_t));
	haveWePerformedTheInitialRead = true;
}

/**
 * Write the private struct for the bootloader EEPROM into
 * the non-volatile memeory address.
 */
void writeBootloaderEEPROM()
{
	int address = flashSSDConfig.EERAMBase + EEPROM_BOOTLOADER_OFFSET;
	FLASH_DRV_Init(&Flash1_InitConfig0, &flashSSDConfig);
    FLASH_DRV_EEEWrite(&flashSSDConfig, address, sizeof(bootloaderEEPROMData_t), bootloaderEEPROMData.packedData);
}
