/*
 * OsWatchDog.h
 *
 *  Created on: Apr 2, 2020
 *      Author: ldanzer
 */

#ifndef SRC_OSWATCHDOG_H_
#define SRC_OSWATCHDOG_H_

#include <stdbool.h>

uint16_t	can1SendWatchCount;
uint16_t	can1RecWatchCount;
uint16_t	can2RecWatchCount;
uint16_t	convertAcdWatchCount;
uint16_t	valveTranWatchCount;
uint16_t	ECP_UDS1WatchCount;
uint16_t	istopWatchCount;



void OsWatchDog(void * parameters);

#endif /* SRC_OSWATCHDOG_H_ */
