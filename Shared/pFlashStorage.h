/*
 * pFlashStorage.h
 *
 *  Created on: Aug 5, 2019
 *      Author: jcrannell-ash
 */

#ifndef SHARED_PFLASHSTORAGE_H_
#define SHARED_PFLASHSTORAGE_H_

#include <stdio.h>

#define PFLASH_DATA_SIZE 256

/* THESE MUST MATCH WHAT IS IN THE LINKER FILES */
#define PFLASH_APP_DATA_MEMEORY_LOCATION  0x00000410
#define PFLASH_BOOT_DATA_MEMEORY_LOCATION 0x00000410

typedef struct
{
	uint8_t year;
	uint8_t week;
	uint8_t patch;
}SoftwareVersion_t;

typedef union
{
	uint8_t allData[PFLASH_DATA_SIZE];
	struct{
		uint8_t  BlockCRC[8];					// CRC for logical block reserve 16 bytes since that is the Flash programming size
		uint8_t VersionNumber;
		uint16_t MinimumHardwareVersionSupported;
		SoftwareVersion_t softwareVersion;
	}dataStruct;
}pFLashData_t;


int pFlashStorage_init();
uint8_t pFlashStorage_getApplicationVersionNumber();
uint8_t pFlashStorage_getBootLoaderVersionNumber();
uint8_t pFlashStorage_getMyVersionNumber();
void pFlashStorage_getApplicationSoftwareVersion(SoftwareVersion_t *softwareVersion);
void pFlashStorage_getBootLoaderSoftwareVersion(SoftwareVersion_t *softwareVersion);

#endif /* SHARED_PFLASHSTORAGE_H_ */
