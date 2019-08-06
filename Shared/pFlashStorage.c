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

pFLashData_t appData;

pFLashData_t bootData;

void readApplicationData();
void readBootLoaderData();

int pFlashStorage_init()
{
	readApplicationData();
	readBootLoaderData();
	return STATUS_SUCCESS;
}

uint16_t pFlashStorage_getApplicationVersionNumber()
{
	return appData.dataStruct.ApplicationVersionNumber;
}

uint16_t pFlashStorage_getBootLoaderVersionNumber()
{
	return bootData.dataStruct.ApplicationVersionNumber;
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
