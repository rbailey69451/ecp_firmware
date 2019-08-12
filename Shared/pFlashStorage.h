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

typedef union
{
	uint8_t allData[PFLASH_DATA_SIZE];
	struct{
		uint16_t VersionNumber;
		uint16_t MinimumHardwareVersionSupported;
	}dataStruct;
}pFLashData_t;

int pFlashStorage_init();
uint16_t pFlashStorage_getApplicationVersionNumber();
uint16_t pFlashStorage_getBootLoaderVersionNumber();


#endif /* SHARED_PFLASHSTORAGE_H_ */
