/*
 * pFlashStorage.h
 *
 *  Created on: Aug 5, 2019
 *      Author: jcrannell-ash
 */

#ifndef SHARED_PFLASHSTORAGE_H_
#define SHARED_PFLASHSTORAGE_H_

#define PFLASH_DATA_SIZE 256
#define PFLASH_DATA_MEMEORY_LOCATION 0x00000410

typedef union
{
	uint8_t allData[PFLASH_DATA_SIZE];
	struct{
		uint16_t ApplicationVersionNumber;
	}dataStruct;
}pFLashData_t;



#endif /* SHARED_PFLASHSTORAGE_H_ */
