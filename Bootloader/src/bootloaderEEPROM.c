/*
 * bootloader_EEPROM.c
 *
 *  Created on: Jul 26, 2019
 *      Author: jcrannell-ash
 */

#include <stdbool.h>

/*Debug State */
static bool state = false;

bool bootloaderEEPROM_GetFalseAccessAttempt()
{

	return state;
}
void bootloaderEEPROM_SetFlaseAccessAttempt(bool input)
{
	state = input;
}

