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


// CRC test
uint8_t crcTestData[] = "123456789";
#define CRC_TEST_RESULT  0x377A6011

static UDS_message_t UdsMessage __attribute__((section(".buffer_ram")));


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
	vTaskDelay(pdMS_TO_TICKS(1000));
	//SEGGER_RTT_printf(0,"test task start\n");

#if 1


#endif
	// TEST code
	uint32_t testCurrentAddress = TEST_START_ADDRESS;
#if 1
	uint32_t testCurrentSize = 512;
	uint32_t testBufferSize = 510;
	uint8_t * testDataSource = NULL;
	uint32_t testCRCResult = 0;

#else // crc test
	uint32_t testCurrentSize = 9;
	uint32_t testBufferSize = 9;
	uint8_t * testDataSource = crcTestData;
	uint32_t testCRCResult = CRC_TEST_RESULT;

	testCurrentSize = 32;
	testBufferSize = 32;
	testDataSource = NULL;
	testCRCResult = 0x4e79dd46;
#endif
	uint32_t testCurrentEndAddress = 0;
	uint8_t transferSequencNUmber = 0;

	testCurrentEndAddress = testCurrentAddress + testCurrentSize;

	// UDS_PARSE test code

	// Securty request Seed
	uint16_t p = 0;
	UdsMessage.data[p++] = SecurityAccess;
	UdsMessage.data[p++] = SecurityAccessRequestSeedProgrammingPPR;
	UdsMessage.size = p;
	UDS_SendMessage(&UdsMessage);

	// give ECP_UDS task time to process the message
	vTaskDelay(pdMS_TO_TICKS(10));

	// Security Send Key
	p = 0;
	UdsMessage.data[p++] = SecurityAccess;
	UdsMessage.data[p++] = SecurityAccessSendKeyProgrammingPPR;
	UdsMessage.data[p++] = 0x19;
	UdsMessage.data[p++] = 0x88;
	UdsMessage.size = p;
	UDS_SendMessage(&UdsMessage);

	// give ECP_UDS task time to process the message
	vTaskDelay(pdMS_TO_TICKS(10));

	/* SEND FINGER PRINT */

	uint16_t supplierID = 0x6429;
	uint32_t serialNumber = 0x12345678;
	p = 0;
	UdsMessage.data[p++] = WriteDataByIdentifier;
	UdsMessage.data[p++] = 0xF1;
	UdsMessage.data[p++] = 0x5A;
	UdsMessage.data[p++] = 1; //Logical Block 1
	UdsMessage.data[p++] = (supplierID>> 8) & 0xFF;
	UdsMessage.data[p++] = (supplierID>> 0) & 0xFF;
	UdsMessage.data[p++] = 19;  //year
	UdsMessage.data[p++] = 3; // month
	UdsMessage.data[p++] = 29; //day
	UdsMessage.data[p++] = (serialNumber>> 24) & 0xFF;
	UdsMessage.data[p++] = (serialNumber>> 16) & 0xFF;
	UdsMessage.data[p++] = (serialNumber>> 8) & 0xFF;
	UdsMessage.data[p++] = (serialNumber>> 0) & 0xFF;
	UdsMessage.size = p;
	UDS_SendMessage(&UdsMessage);




	// give ECP_UDS task time to process the message
	vTaskDelay(pdMS_TO_TICKS(10));
	// erase memory
	p = 0;
	UdsMessage.data[p++] = RoutineControl;
	UdsMessage.data[p++] = StartRoutinePPR;
	UdsMessage.data[p++] = (RoutineEraseMemory >> 8) & 0xFF;
	UdsMessage.data[p++] = (RoutineEraseMemory ) & 0xFF;
	UdsMessage.data[p++] = 0x01; //addressFormatIdentifier (always 0x01)
	UdsMessage.data[p++] = MemoryAddressIndexApplication;  // address index
	UdsMessage.size = p;
	UDS_SendMessage(&UdsMessage);

	// give ECP_UDS task time to process the message
	vTaskDelay(pdMS_TO_TICKS(10));

	while ( !UdsFlashProgramming_EraseComplete())
	{
		vTaskDelay(pdMS_TO_TICKS(20));
	}


	// Download request
	p = 0;
	UdsMessage.data[p++] = RequestDownload;
	UdsMessage.data[p++] = 0x00;	// Data format Should be 0x00
	UdsMessage.data[p++] = 0x44;	// Size format
	UdsMessage.data[p++] = (testCurrentAddress >> 24) & 0xFF;
	UdsMessage.data[p++] = (testCurrentAddress >> 16) & 0xFF;
	UdsMessage.data[p++] = (testCurrentAddress >>  8) & 0xFF;
	UdsMessage.data[p++] = (testCurrentAddress      ) & 0xFF;
	UdsMessage.data[p++] = (testCurrentSize >> 24) & 0xFF;
	UdsMessage.data[p++] = (testCurrentSize >> 16) & 0xFF;
	UdsMessage.data[p++] = (testCurrentSize >>  8) & 0xFF;
	UdsMessage.data[p++] = (testCurrentSize      ) & 0xFF;
	UdsMessage.size = p;
	UDS_SendMessage(&UdsMessage);

	// give ECP_UDS task time to process the message
	vTaskDelay(pdMS_TO_TICKS(10));

	transferSequencNUmber = 1; // Start at 1 per spec
	while (testCurrentAddress < testCurrentEndAddress) {

		if ((testCurrentAddress+testBufferSize) > testCurrentEndAddress ) {
			testBufferSize = testCurrentEndAddress - testCurrentAddress;
		}

		// Download request
		p = 0;
		UdsMessage.data[p++] = TransferData;
		UdsMessage.data[p++] = transferSequencNUmber++;	// Data format Should be 0x00
		for (int i=0; i < testBufferSize; i++) {
			if ( testDataSource != NULL) {
				UdsMessage.data[p++] = *testDataSource++;
			} else {
				UdsMessage.data[p++] = (uint8_t) (i & 0xFF);
			}
		}
		UdsMessage.size = p;
		UDS_SendMessage(&UdsMessage);

		// give ECP_UDS task time to process the message
		vTaskDelay(pdMS_TO_TICKS(10));

		while(!UdsFlashProgramming_TransferComplete()) {
			//wait until transfer is complete
			vTaskDelay(pdMS_TO_TICKS(1));
		}

		testCurrentAddress += testBufferSize;
	}

	// exit download
	p = 0;
	UdsMessage.data[p++] = RequestTransferExit;

	UdsMessage.size = p;
	UDS_SendMessage(&UdsMessage);

	// give ECP_UDS task time to process the message
	vTaskDelay(pdMS_TO_TICKS(10));

	// do check
	p = 0;
	UdsMessage.data[p++] = RoutineControl;
	UdsMessage.data[p++] = StartRoutinePPR;
	UdsMessage.data[p++] = (RoutineCheckMemory >> 8) & 0xFF;
	UdsMessage.data[p++] = (RoutineCheckMemory ) & 0xFF;
	// add CRC number of bytes and CRC
	UdsMessage.data[p++] = 0;
	UdsMessage.data[p++] = 4;
	for (int i = 0; i < 4; i++) {
		UdsMessage.data[p++] =  (testCRCResult >> (8*(3-i))) &0xFF;
	}
	// Add Signature number of bytes and Signature
	UdsMessage.data[p++] = 0;
	UdsMessage.data[p++] = 128;
	for (int i = 0; i < 128; i++) {
		UdsMessage.data[p++] =  0;
	}
	UdsMessage.size = p;
	UDS_SendMessage(&UdsMessage);

	// give ECP_UDS task time to process the message
	vTaskDelay(pdMS_TO_TICKS(10));

	// do compatibility
	p = 0;
	UdsMessage.data[p++] = RoutineControl;
	UdsMessage.data[p++] = StartRoutinePPR;
	UdsMessage.data[p++] = (RoutineCheckCompatibilityDependencies >> 8) & 0xFF;
	UdsMessage.data[p++] = (RoutineCheckCompatibilityDependencies ) & 0xFF;
	UdsMessage.size = p;
	UDS_SendMessage(&UdsMessage);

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

