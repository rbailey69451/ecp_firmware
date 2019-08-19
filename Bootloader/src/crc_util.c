/*
 * crc_util.c
 *
 *  Created on: Aug 19, 2019
 *      Author: jott
 */

#include <stdint.h>
#include "crc_driver.h"


#define INST_CRC1 (0U)

#define CRC_CTRL_SEED  (CRC_CTRL_TCRC(1) | CRC_CTRL_WAS(1) | CRC_CTRL_FXOR(0) CRC_CTRL_TOTR(0) | CRC_CTRL_TOT(0) )
#define CRC_CTRL_DATA  (CRC_CTRL_TCRC(1) | CRC_CTRL_WAS(0) | CRC_CTRL_FXOR(0) CRC_CTRL_TOTR(0) | CRC_CTRL_TOT(0) )
// CRC32 / CKSUM
#define CRC_SEED  0x00000000
#define CRC_POLY  0x04C11DB7


/* CRC Initialization function
*
 * Function: UdsFlashProgramming_InitCRC
 * Input: 	none
 * Return: 	none
 * Notes:   Initializes the CRC module for 32 bit CRC
 *          IEEE 32 CRC (see: https://en.wikipedia.org/wiki/Cyclic_redundancy_check#CRC-32_algorithm)
 *          Ploy = 0x04C11DB7
 *          Seed = 0x00000000
 *
 *          This function should be called prior to starting the CRC calculation.
 *          on return the CRC module is ready to start calculating the CRC
 */
/*  CRC_CTRL_TCRC(1)		// 32 bit CRC
 *  CRC_CTRL_WAS(1)			// set Seed
 *  CRC_CTRL_FXOR(0)		// No XOR on REad of CRC
 *  CRC_CTRL_TOTR(0)		// No transpose on Read
 *  CRC_CTRL_TOT(0)         // No transpose on writes
 */

void CRC_init( void )
{
	crc_user_config_t crc1_InitConfig0;

	// TODO: Calling CRC routines are failing just return for now
	return;

	CRC_DRV_GetDefaultConfig(&crc1_InitConfig0);
	CRC_DRV_Init(INST_CRC1, &crc1_InitConfig0);

	crc1_InitConfig0.complementChecksum = true;
	crc1_InitConfig0.writeTranspose = CRC_TRANSPOSE_NONE;
	crc1_InitConfig0.seed = CRC_SEED;
	crc1_InitConfig0.polynomial = CRC_POLY;
	crc1_InitConfig0.crcWidth = CRC_BITS_32;


	status_t crc_status = CRC_DRV_Configure(INST_CRC1, &crc1_InitConfig0);

	if (crc_status != STATUS_SUCCESS) {
		// CRC not ready
	}

}

/* CRC Appends a block of bytes to the current CRC calculation
*
 * Function: UdsFlashProgramming_CRCWriteData
 * Input: 	data - uint8_t * pointer to data
 *          dataSize - size of data (number of bytes)
 * Return: 	none
 * Notes:   Writes data to compute CRC
 *
 *          This function should be called to append data to current CRC
 *          It can be called multiple times
 */
void CRC_WriteData( uint8_t * data, uint32_t dataSize )
{
	// TODO: Calling CRC routines are failing just return for now
	return;
	CRC_DRV_WriteData(INST_CRC1, data, dataSize);

}

/* CRC This function returns the current result of the CRC calculation.
*
 * Function: UdsFlashProgramming_CRCWriteData
 * Input: 	none
 * Return: 	32 bit CRC
 * Notes:   returns CRC Result
 *
 *          This function should be called to getrresults of th current CRC
 */
uint32_t CRC_GetResult( void )
{
	// TODO: Calling CRC routines are failing just return for now
	return 0;

	return CRC_DRV_GetCrcResult (INST_CRC1);
}


