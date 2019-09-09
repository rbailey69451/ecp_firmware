/*
 * pFlashStorage.c
 *
 *  Created on: Aug 5, 2019
 *      Author: jcrannell-ash
 */

#include "pFlashStorage.h"
#include "status.h"
#include <string.h>
#include <stdio.h>
#ifdef FLASHLOADER
#include "bootloaderDefines.h"
#else
#include "applicationDefines.h"
#endif

pFLashData_t appData;
pFLashData_t bootData;

/*Store data into PFLASH*/
//TODO: Put this structure in shared code, but use #defines that are separated by projects
const pFLashData_t pFlashData __attribute__((section(".flash_buffer"))) =
{
	.dataStruct =
	{
			/* BlockCRC MUST always be first so that it is at address offset 0x410
			 * The code that calculates the CRC of the logical Block expects the CRC at this offset
			 * The 8 bytes at this offset are not included in the CRC calculation
			 */
			.BlockCRC = {},
			.VersionNumber = VERSION_NUMBER,
			.MinimumHardwareVersionSupported = MIN_HARDWARE_VERSION_SUPPORTED,
			.softwareVersion =
			{
					.year = BUILD_YEAR,
					.week = BUILD_WEEK,
					.patch = BUILD_PATCH_NUMBER,
			}
	}
};


void readApplicationData();
void readBootLoaderData();

int pFlashStorage_init()
{
	readApplicationData();
	readBootLoaderData();
	return STATUS_SUCCESS;
}

uint8_t pFlashStorage_getApplicationVersionNumber()
{
	return appData.dataStruct.VersionNumber;
}

uint8_t pFlashStorage_getBootLoaderVersionNumber()
{
	return bootData.dataStruct.VersionNumber;
}

uint8_t pFlashStorage_getMyVersionNumber()
{
#ifdef FLASHLOADER
	return bootData.dataStruct.VersionNumber;
#else
	return appData.dataStruct.VersionNumber;
#endif
}



void pFlashStorage_getApplicationSoftwareVersion(SoftwareVersion_t *softwareVersion)
{
	memcpy(softwareVersion, &appData.dataStruct.softwareVersion, sizeof(SoftwareVersion_t));

}

void pFlashStorage_getBootLoaderSoftwareVersion(SoftwareVersion_t *softwareVersion)
{
	memcpy(softwareVersion, &bootData.dataStruct.softwareVersion, sizeof(SoftwareVersion_t));
}

/* Private Functions */

void readApplicationData()
{
	memcpy(&appData,(void *)PFLASH_APP_DATA_MEMEORY_LOCATION, PFLASH_DATA_SIZE);
}

void readBootLoaderData()
{
	memcpy(&bootData,(void *)PFLASH_BOOT_DATA_MEMEORY_LOCATION, PFLASH_DATA_SIZE);
}
