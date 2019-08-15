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
#include "ECP_UDS.h"
/* Free rtos includes */
#include "FreeRTOS.h"
#include "task.h"
//#include "SEGGER_RTT.h"

/* TEST DATA */
/* make a size a multiple of 16 */

#define TEST_START_ADDRESS   0x00040000
//#define TEST_INC_ADDRESS     0x00000200
//#define TEST_MAX_ADDRESS     0x0007FFFF
// test 10 blocks of 10 bytes
#define TEST_INC_ADDRESS     0x00000200
#define TEST_MAX_ADDRESS     0x00041000
#define TEST_DOWNLOAD_SIZE   ((uint32_t)(uint32_t)TEST_MAX_ADDRESS-(uint32_t)TEST_START_ADDRESS)


/* RTOS task that implements the UDS Application up date
*
 * Function: TestTask_main
 * Input: 	RTOS parameters (none)
 * Return: 	none
 * Notes: 	Tests Flash programming
 */
void TestTask_main(void * argument)
{
	UDS_message_t UdsMessage;
	// wait a bit for other tasks to start
	vTaskDelay(pdMS_TO_TICKS(1000));
	//SEGGER_RTT_printf("test task start\n");

#if 0
	// UDS_PARSE test code
	// Download request
	uint8_t p = 0;
	UdsMessage.data[p++] = RequestDownload;
	UdsMessage.data[p++] = 0x00;	// Data format Should be 0x00
	UdsMessage.data[p++] = 0x44;	// Size format
	UdsMessage.data[p++] = 0x01;
	UdsMessage.data[p++] = 0x23;
	UdsMessage.data[p++] = 0x45;
	UdsMessage.data[p++] = 0x67;
	UdsMessage.data[p++] = 0x89;
	UdsMessage.data[p++] = 0xAB;
	UdsMessage.data[p++] = 0xCD;
	UdsMessage.data[p++] = 0xEF;
	UdsMessage.size = p;
	UDS_SendMessage(&UdsMessage);

	/* Send a test message to the UDS_Parse function */
	UDS_message_t message;
	message.data[0] = 0x27;
	message.data[1] = 0x11;
	message.size = 2;
	UDS_SendMessage(&message);
#endif
	// TEST code
	fl_message_t testMessage;
	data_buffer_t * testBuffer = NULL;
	uint32_t testCurrentAddress = TEST_START_ADDRESS;

	testMessage.ID = FL_MESS_ERASE;
	testMessage.payload.erase.index = MemoryAddressIndexApplication;
	testMessage.payload.erase.surpressPPR = true;
	UdsFlashProgramming_SendMessage(&testMessage);
	while ( !UdsFlashProgramming_EraseComplete()) {
		vTaskDelay(pdMS_TO_TICKS(20));
	}

	vTaskDelay(pdMS_TO_TICKS(1000));

	testMessage.ID = FL_MESS_REQUEST_DOWNLOAD;
	testMessage.payload.reqDownload.start_address = testCurrentAddress;
	testMessage.payload.reqDownload.size = 128;
	testMessage.payload.reqDownload.format = 0x00;
	UdsFlashProgramming_SendMessage(&testMessage);

	while (testCurrentAddress < TEST_MAX_ADDRESS) {
		while((testBuffer = UdsFlashProgramming_GetBufferFromPool()) == NULL)
		{
			vTaskDelay(pdMS_TO_TICKS(1));
		}


		for (int i=1; i < testBuffer->buffer_size; i++) {
			testBuffer->data[i] = i;
		}
		//testBuffer->data_size = testBuffer->buffer_size;
		testBuffer->data_size = TEST_INC_ADDRESS;


		testMessage.ID = FL_MESS_TRANSFER_DATA;
		testMessage.payload.data.data_buffer = testBuffer;

		UdsFlashProgramming_SendMessage(&testMessage);

		while(!UdsFlashProgramming_TransferComplete()) {
			//wait until transfer is complete
			vTaskDelay(pdMS_TO_TICKS(1));
		}

		testCurrentAddress += TEST_INC_ADDRESS;
	}

	// exit download
	testMessage.ID = FL_MESS_TRANSFER_EXIT;
	UdsFlashProgramming_SendMessage(&testMessage);

	// do check
	//testMessage.ID = FL_MESS_CHECK;
	//UdsFlashProgramming_SendMessage(&testMessage);

	while (UdsFlashProgramming_MemoryCheckActive()) {
		// wait until verify is complete
		vTaskDelay(pdMS_TO_TICKS(1));
	}

	// *** end TEST code


	while(1)
	{
		//wait here

		vTaskDelay(pdMS_TO_TICKS(10000));
	}

}

