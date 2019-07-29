/*
 * bootloader_EEPROM.h
 *
 *  Created on: Jul 26, 2019
 *      Author: jcrannell-ash
 */

#ifndef BOOTLOADER_EEPROM_H_
#define BOOTLOADER_EEPROM_H_

#define EEPROM_BOOTLOADER_OFFSET 1024

typedef struct
{
	uint8_t Security_FalseAccessAttempt; //DPRS 1352
} bootloaderEEPROMData_t;

bool bootloaderEEPROM_GetFalseAccessAttempt();
void bootloaderEEPROM_SetFlaseAccessAttempt(bool input);


#endif /* BOOTLOADER_EEPROM_H_ */
