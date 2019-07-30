/*
 * TestTask.c
 *
 *  Created on: Jul 26, 2019
 *      Author: jott
 */
/* test code to exercise the program flash with out having a CAN bus handy */

#include <stdint.h>
#include <stdio.h> //debug
#include <string.h>

#include "UdsFlashProgramming.h"
/* Free rtos includes */
#include "FreeRTOS.h"
#include "task.h"

/* TEST DATA */
/* make a size a multiple of 16 */

#define TEST_START_ADDRESS   0x00040000
#define TEST_INC_ADDRESS     0x00001000
#define TEST_MAX_ADDRESS     0x0007FFFF



/* RTOS task that implements the UDS Application up date
*
 * Function: TestTask_main
 * Input: 	RTOS parameters (none)
 * Return: 	none
 * Notes: 	Tests Flash programming
 */
void TestTask_main(void * argument)
{

	// wait a bit for other tasks to start
	vTaskDelay(1000/portTICK_PERIOD_MS);

	// TEST code
	fl_message_t testMessage;
	data_buffer_t * testBuffer = NULL;
	uint32_t testCurrentAddress = TEST_START_ADDRESS;

	while (testCurrentAddress < TEST_MAX_ADDRESS) {
		while((testBuffer = UdsFlashProgramming_GetBufferFromPool()) == NULL)
		{
			vTaskDelay(10 / portTICK_PERIOD_MS);
		}


		for (int i=1; i < testBuffer->buffer_size; i++) {
			testBuffer->data[i] = i;
		}
		testBuffer->data_size = testBuffer->buffer_size;


		testMessage.ID = FL_MESS_ADDRESS;
		testMessage.payload.address.start_address = testCurrentAddress;
		testMessage.payload.address.size = testBuffer->buffer_size;

		UdsFlashProgramming_SendMessage(&testMessage);

		testMessage.ID = FL_MESS_ERASE;
		testMessage.payload.address.start_address = testCurrentAddress;
		testMessage.payload.address.size = testBuffer->buffer_size;

		UdsFlashProgramming_SendMessage(&testMessage);


		testMessage.ID = FL_MESS_DATA;
		testMessage.payload.data.data_buffer = testBuffer;

		UdsFlashProgramming_SendMessage(&testMessage);

		vTaskDelay(200 / portTICK_PERIOD_MS);
		testMessage.ID = FL_MESS_VERIFY;
		testMessage.payload.address.start_address = testCurrentAddress;
		testMessage.payload.address.size = testBuffer->buffer_size;
		UdsFlashProgramming_SendMessage(&testMessage);

		vTaskDelay(10 / portTICK_PERIOD_MS);
		testCurrentAddress += TEST_INC_ADDRESS;
	}



	// *** end TEST code


	while(1)
	{
		//wait here

		vTaskDelay(10000 / portTICK_PERIOD_MS);
	}

}

