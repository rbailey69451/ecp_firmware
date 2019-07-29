/*
 * flashLoader.c
 *
 *  Created on: Jul 23, 2019
 *      Author: jcrannell-ash
 */

#include <stdint.h>
#include <stdio.h> //debug
#include <string.h>

#include "flashLoader.h"
#include "flash_driver.h"
#include "flash1.h"
/* Free rtos includes */
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"


/* local variables */
/* Data buffer pool */
#define BUFFER_SIZE 4096
#define BUFFERS_IN_POOL	2
static char buffer_pool[ BUFFER_SIZE * BUFFERS_IN_POOL ];

/* Declare a FLASH config struct which initialized by FlashInit, and will be used by all flash operations */
flash_ssd_config_t flashSSDConfig;

uint8_t tempData[100] =
{ 0, 1, 2, 3, 4, 5, 6, 7, 8, 9,
 10,11,12,13,14,15,16,17,18,19,
 20,21,22,23,24,25,26,27,28,29,
 30,31,32,33,34,35,36,37,38,39,
 40,41,42,43,44,45,46,47,48,49,
 50,51,52,53,54,55,56,57,58,59,
 60,61,62,63,64,65,66,67,68,69,
 70,71,72,73,74,75,76,77,78,79,
 80,81,82,83,84,85,86,87,88,89,
 90,91,92,93,94,95,96,97,98,99
};

/* message */
static QueueHandle_t FL_message_queue = 0;



/* RTOS task that implements the UDS Application up date
*
 * Function: FlashLoader_main
 * Input: 	RTOS parameters (none)
 * Return: 	none
 * Notes: 	Execute ISO-TP polling and check for received messages
 */
void FlashLoader_main(void * argument)
{

	FL_message_queue = xQueueCreate( 10, sizeof( fl_message_t ) );
		if( FL_message_queue == 0 )
		{
			// Queue was not created and must not be used.
			// TODO: add error handling
		}


	while(1)
	{

		// wait on message


		static int command = 0; /* We don't currently have a method to modify this from cmd line, so instead we can modify memory to set the command. */
		int ret = STATUS_SUCCESS;
		static int address = 0;
		static uint8_t checkData[200];
		switch(command)
		{
			/*Default case */
			case 0:
			break;
			/*Initialize the Memory unit*/
			case 1:
			    /* Always initialize the driver before calling other functions */
			    ret = FLASH_DRV_Init(&Flash1_InitConfig0, &flashSSDConfig);
			    address = flashSSDConfig.PFlashBase + (flashSSDConfig.PFlashSize/2);
			    //DEV_ASSERT(STATUS_SUCCESS == ret);
				command = 0;
				break;
			/* Erase the data at the section */
			case 2:
				ret = FLASH_DRV_EraseSector(&flashSSDConfig, address, FEATURE_FLS_PF_BLOCK_SECTOR_SIZE);
				command = 0;
				break;
			/*Write some Data*/
			case 3:
				ret = FLASH_DRV_Program(&flashSSDConfig, address, FEATURE_FLS_PF_BLOCK_WRITE_UNIT_SIZE, tempData);
				command = 0;
				break;
			/*Check the data at the block we wrote */
			case 4:
				for(int i=0;i<200;i++)
				{
					checkData[i] = 0;
				}
				memcpy(checkData,(void *)address,200);
				command = 0;
				break;
			default:
				command = 0;
				break;
		}
		if(ret != STATUS_SUCCESS)
		{
			printf("Optimize this you cow! %d %d", ret, checkData[44]);
			ret = -1;
		}
		vTaskDelay(5000);
	}
}



/* API call to send message to flashloader task
*
 * Function: fl_send_message
 * Input: 	message - message to send
 * Return: 	0 if success, 1 if message couldn't be set
 * Notes: 	The message is copied upon success
 */
int flashloader_SendMessage(fl_message_t* message)
{
	int ret_val = 1; // assume failure

	if(!FL_message_queue) {
		if (xQueueSend( FL_message_queue, message, 0 ) == pdTRUE) {
			ret_val = 0;
		}
	}
	return ret_val;
}
