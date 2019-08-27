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
#include "ECP_UDS.h"

#define SIZE_OF_EEPROM_DATA 98
#define SOLENOID_MAP_SIZE 20
#define TIMING_SIZE 10
#define FINGERPRINT_SIZE 20
#define SERIAL_NUMBER_SIZE 10

#define VERSION_AND_SIZE_SIZE 2
/* In production update this version number so if in the future you
 * need to rearrange the system, you know what EEPROM storage they have */
#define EEPROM_VERSION 1

#define NUMBER_OF_LOGICAL_BLOCKS 2

typedef enum
{
	isSoftwareValid = 0x01,
	isSoftwareMismatch = 0x02,
	isHardwareMismatch = 0x04,
	isMemeoryErased = 0x08,
}statusInformationBits_t;

typedef struct __attribute__ ((packed))
{
	uint16_t SupplierIdentification;
	uint8_t Year;
	uint8_t Month;
	uint8_t Day;
	uint32_t DiagnosticToolSerialNumber;
}FingerPrint_t;

typedef struct __attribute__ ((packed))
{
	uint8_t statusInformation; //statusInformationBits_t
	FingerPrint_t fingerPrint;
} LogicalBlockStatus_t;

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
		uint8_t SessionControl; //DiagnosticSessionTypes
		LogicalBlockStatus_t FingerPrint[NUMBER_OF_LOGICAL_BLOCKS];
		uint16_t ReprogrammingAttemptCounter;
		uint32_t HistoricalInterrogationRecord; //Turn into a struct so we get get only 3 bytes
		uint32_t VINOdometerCounter;
		uint32_t VINOdometerCounterLimit;
		uint16_t ConfigurationWriteCounter;
		uint16_t AdjustBlockSizeandSTminParameter;
		uint16_t CompatibilityList;
		uint32_t ActiveDiagnosticInformation;
		uint16_t ECUConfiguration;
		uint32_t DiagnosticSpecificationInformation;
		uint8_t ECUSerialNumber[SERIAL_NUMBER_SIZE]; //10 bytes A0010023099 page 36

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
DiagnosticSessionTypes EEPROM_GetSessionControl();
void EEPROM_SetSessionControl(DiagnosticSessionTypes value);
uint8_t EEPROM_GetLogicalBlock1_StatusInformation();
void EEPROM_SetLogicalBlock1_StatusInformation(uint8_t value);

int EEPROM_SetFingerPrint(uint8_t logicalBlock, uint8_t * fingerPrint);
void EEPROM_GetFingerPrints(uint8_t * fingerPrintsOut);

#endif /* EEPROM_H_ */
