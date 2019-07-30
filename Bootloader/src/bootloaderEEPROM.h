/*
 * bootloader_EEPROM.h
 *
 *  Created on: Jul 26, 2019
 *      Author: jcrannell-ash
 */

#ifndef BOOTLOADER_EEPROM_H_
#define BOOTLOADER_EEPROM_H_

#include <stdbool.h>
#include <stdint.h>

#define EEPROM_BOOTLOADER_OFFSET 0x100

#define SIZE_OF_BOOTLOADER_EEPROM_DATA 1

typedef union
{
	uint8_t packedData[SIZE_OF_BOOTLOADER_EEPROM_DATA];
	struct{
		bool Security_FalseAccessAttempt; //DPRS 1352
		//If more data is added to the EEPROM, incremement the packedData size above.
	} dataStruct;
}bootloaderEEPROMData_t;

bool bootloaderEEPROM_GetFalseAccessAttempt();
void bootloaderEEPROM_SetFlaseAccessAttempt(bool input);


#endif /* BOOTLOADER_EEPROM_H_ */
