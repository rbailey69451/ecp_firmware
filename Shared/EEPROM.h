/*
 * EEPROM.h
 *
 *  Created on: Jul 26, 2019
 *      Author: jcrannell-ash
 */

#ifndef EEPROM_H_
#define EEPROM_H_

#include <stdbool.h>
#include <stdint.h>

#define SIZE_OF_EEPROM_DATA 5

typedef union
{
	uint8_t packedData[SIZE_OF_EEPROM_DATA];
	struct{
		bool Security_FalseAccessAttempt; //DPRS 1352
		int Security_ExtraSeedValueForRand;
		//If more data is added to the EEPROM, incremement the packedData size above.
	} dataStruct;
}EEPROMData_t;

bool EEPROM_GetFalseAccessAttempt();
void EEPROM_SetFlaseAccessAttempt(bool input);
int EEPROM_GetExtraSeedValueForRand();
void EEPROM_SetExtraSeedValueForRand(int value);


#endif /* EEPROM_H_ */
