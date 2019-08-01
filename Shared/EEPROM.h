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

#define SIZE_OF_EEPROM_DATA 25
#define SOLENOID_MAP_SIZE 20

typedef union
{
	uint8_t packedData[SIZE_OF_EEPROM_DATA];
	struct{
		uint8_t solenoidMap[SOLENOID_MAP_SIZE];
		bool Security_FalseAccessAttempt; //DPRS 1352
		int Security_ExtraSeedValueForRand;
		//If more data is added to the EEPROM, incremement the packedData size above.
	} dataStruct;
}EEPROMData_t;

void EEPROM_init();
bool EEPROM_GetFalseAccessAttempt();
void EEPROM_SetFlaseAccessAttempt(bool input);
int EEPROM_GetExtraSeedValueForRand();
void EEPROM_SetExtraSeedValueForRand(int value);
void EEPROM_GetSolenoidMap(uint8_t* solenoidMap);
void EEPROM_SetSolenoidMap(uint8_t* solenoidMap);


#endif /* EEPROM_H_ */
