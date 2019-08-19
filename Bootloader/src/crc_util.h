/*
 * crc_util.h
 *
 *  Created on: Aug 19, 2019
 *      Author: jott
 */

#ifndef SRC_CRC_UTIL_H_
#define SRC_CRC_UTIL_H_


void CRCUtil_Init( void );
void CRCUtil_WriteData( uint8_t * data, uint32_t dataSize );
uint32_t CRCUtil_GetResult( void );



#endif /* SRC_CRC_UTIL_H_ */
