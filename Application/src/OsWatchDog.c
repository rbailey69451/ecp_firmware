/*
 * OsWatchDog.c
 *
 *  Created on: Apr 2, 2020
 *      Author: ldanzer
 */



#include "FreeRTOS.h"
#include "SEGGER_RTT.h"
#include "S32K144_Functions.h"
#include "OsWatchDog.h"
#include "task.h"

#define TIMEOUT_FOR_RESET	10000


uint16_t	can1SendWatchCount = 0;
uint16_t	can1RecWatchCount = 0;
uint16_t	can2RecWatchCount = 0;
uint16_t	convertAcdWatchCount = 0;
uint16_t	valveTranWatchCount = 0;
uint16_t	ECP_UDS1WatchCount = 0;
uint16_t	istopWatchCount = 0;

//This task will increment a counter. when it passes the timeout, the board resets
//The counter needs to be reset to zero by the other tasks in the system.

void OsWatchDog(void * parameters)

{

	bool needToReset = false;
	for( ;; )
	{
		can1SendWatchCount++;
		can1RecWatchCount++;
		can2RecWatchCount++;
		convertAcdWatchCount++;
		valveTranWatchCount++;
		ECP_UDS1WatchCount++;
		istopWatchCount++;

		if(can1SendWatchCount >= TIMEOUT_FOR_RESET)
		{
			needToReset = true;
		}
		if(can1RecWatchCount >= TIMEOUT_FOR_RESET)
		{
			needToReset = true;
		}

		if(can2RecWatchCount >= TIMEOUT_FOR_RESET)
		{
			needToReset = true;
		}

		if(convertAcdWatchCount >= TIMEOUT_FOR_RESET)
		{
			needToReset = true;
		}

		if(valveTranWatchCount >= TIMEOUT_FOR_RESET)
		{
			needToReset = true;
		}
		if(ECP_UDS1WatchCount >= TIMEOUT_FOR_RESET)
		{
			needToReset = true;
		}
		if(istopWatchCount >= TIMEOUT_FOR_RESET)
		{
			needToReset = true;
		}

		if(needToReset == true)
		{
			S32K144_SystemSoftwareReset();
		}


		vTaskDelay(1);
	}
}
