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

#define SIZE_OF_EEPROM_DATA 37
#define SOLENOID_MAP_SIZE 20
#define TIMING_SIZE 10

/* In production update this version number so if in the future you
 * need to rearrange the system, you know what EEPROM storage they have */
#define EEPROM_VERSION 1

//TODO: Add PACKED compiler Flag
typedef union __attribute__ ((packed))
{
	uint8_t packedData[SIZE_OF_EEPROM_DATA];
	struct __attribute__ ((packed)){
		uint8_t EEPromVersion;
		uint8_t EEPromSize;
		uint8_t solenoidMap[SOLENOID_MAP_SIZE];
		uint8_t uds_nmTiming[TIMING_SIZE];
		uint8_t Security_FalseAccessAttempt; //DPRS 1352
		uint32_t Security_ExtraSeedValueForRand;
		/******** READ ME: ***********
		 * If more data is added to the EEPROM, update the packedData size above.
		 * In production Data should only be added to the end of the EEPROM To
		 * avoid any and all failures of data being misaligned
		 */
	} dataStruct;
}EEPROMData_t;

int EEPROM_init();
bool EEPROM_GetFalseAccessAttempt();
void EEPROM_SetFlaseAccessAttempt(bool input);
int EEPROM_GetExtraSeedValueForRand();
void EEPROM_SetExtraSeedValueForRand(int value);
void EEPROM_GetSolenoidMap(uint8_t* solenoidMap);
void EEPROM_SetSolenoidMap(uint8_t* solenoidMap);


#endif /* EEPROM_H_ */
