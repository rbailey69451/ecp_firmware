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
#define TEST_DATA_SIZE 128
uint8_t tempData[TEST_DATA_SIZE] =
{ 0, 1, 2, 3, 4, 5, 6, 7, 8, 9,
 10,11,12,13,14,15,16,17,18,19,
 20,21,22,23,24,25,26,27,28,29,
 30,31,32,33,34,35,36,37,38,39,
 40,41,42,43,44,45,46,47,48,49,
 50,51,52,53,54,55,56,57,58,59,
 60,61,62,63,64,65,66,67,68,69,
 70,71,72,73,74,75,76,77,78,79,
 80,81,82,83,84,85,86,87,88,89,
 90,91,92,93,94,95,96,97,98,99,
 100,101,102,103,104,105,106,107,108,109,
 110,111,112,113,114,115,116,117,118,119,
 120,121,122,123,124,125,126,127
};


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
	data_buffer_t * testBuffer = UdsFlashProgramming_GetBufferFromPool();


	if (testBuffer == NULL) {
		// error condition
		while (1) {

		}
	}
	// copy test data into

	for (int i=1; i < TEST_DATA_SIZE; i++) {
		testBuffer->data[i] = tempData[i];
	}
	testBuffer->data_size = TEST_DATA_SIZE;


	testMessage.ID = FL_MESS_ADDRESS;
	testMessage.payload.address.start_address = 0x00040000;
	testMessage.payload.address.size = TEST_DATA_SIZE;

	UdsFlashProgramming_SendMessage(&testMessage);

	testMessage.ID = FL_MESS_ERASE;
	testMessage.payload.address.start_address = 0x00040000;
	testMessage.payload.address.size = TEST_DATA_SIZE;

	UdsFlashProgramming_SendMessage(&testMessage);


	testMessage.ID = FL_MESS_DATA;
	testMessage.payload.data.data_buffer = testBuffer;

	UdsFlashProgramming_SendMessage(&testMessage);

	vTaskDelay(200 / portTICK_PERIOD_MS);
	testMessage.ID = FL_MESS_VERIFY;
	testMessage.payload.address.start_address = 0x00040000;
	testMessage.payload.address.size = TEST_DATA_SIZE;
	UdsFlashProgramming_SendMessage(&testMessage);


	// *** end TEST code


	while(1)
	{
		//wait here

		vTaskDelay(10000 / portTICK_PERIOD_MS);
	}

}

