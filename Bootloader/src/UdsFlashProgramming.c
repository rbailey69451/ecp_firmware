/*
 * flashLoader.c
 *
 *  Created on: Jul 23, 2019
 *      Author: jcrannell-ash
 */

#include <stdint.h>
#include <stdio.h> //debug
#include <string.h>

#include "UdsFlashProgramming.h"
#include "flash_driver.h"
#include "flash1.h"
/* Free rtos includes */
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"


/* local variables */
/* Data buffer pool */
// TODO: Determine correct size
#define BUFFER_SIZE 512
#define BUFFERS_IN_POOL	1
#define BUFFER_FREE   1
#define BUFFER_INUSE  0
static data_buffer_t bufferPool[BUFFERS_IN_POOL];
static uint8_t bufferPoolData[ BUFFER_SIZE * BUFFERS_IN_POOL ];
static uint8_t bufferPoolFree[BUFFERS_IN_POOL];
static uint8_t bufferPoolInitialized = 0;

/* Seed and Key */
uint16_t lastSeedSent = 2019;
uint8_t  ProgrammingIsLocked = 1;

/* Declare a FLASH config struct which initialized by FlashInit, and will be used by all flash operations */
flash_ssd_config_t flashSSDConfig;

/* task control */
#define IDLE_WAIT_TIME_MS      (100/portTICK_PERIOD_MS)
#define WRITE_WAIT_TIME_MS     (5/portTICK_PERIOD_MS)
#define NO_WAIT_TIME           0

typedef enum fl_state {
	FL_STATE_IDLE = 0,
	FL_STATE_INIT = 1,
	FL_STATE_ERASE = 2,
	FL_STATE_WRITE = 3,
	FL_STATE_VERIFY = 4,
	FL_STATE_ABORT = 5,

} fl_state_t;

static uint32_t addressStart = 0x00040000;   // set to half way mark
static uint32_t addressCurrent = 0x00040000;   // set to half way mark
static uint16_t	bytesToWrite = 0;
static uint8_t * dataToWrite = NULL;
static data_buffer_t * dataBufferTowrite = NULL;
static fl_state_t currentState = FL_STATE_IDLE;
static fl_state_t nextState = FL_STATE_IDLE;
volatile TickType_t flashStart = 0;
volatile TickType_t flashEnd = 0;
volatile TickType_t flashTime = 0;
volatile TickType_t flashMin = 100000;
volatile TickType_t flashMax = 0;
volatile float flashNum = 0;
volatile float flashTotal = 0;
volatile float flashAve = 0;

volatile TickType_t flashPhaseStart = 0;
volatile TickType_t flashPhaseEnd = 0;
volatile TickType_t flashPhaseTime = 0;
volatile TickType_t flashPhaseMin = 100000;
volatile TickType_t flashPhaseMax = 0;
volatile float flashPhaseNum = 0;
volatile float flashPhaseTotal = 0;
volatile float flashPhaseAve = 0;

volatile TickType_t flashEraseStart = 0;
volatile TickType_t flashEraseEnd = 0;
volatile TickType_t flashEraseTime = 0;
volatile TickType_t flashEraseMin = 100000;
volatile TickType_t flashEraseMax = 0;
volatile float flashEraseNum = 0;
volatile float flashEraseTotal = 0;
volatile float flashEraseAve = 0;


/* message */
static QueueHandle_t FL_message_queue = 0;
static fl_message_t messageIn;


/* static functions */
static void UdsFlashProgramming_BufferPoolInit ( void );

/* RTOS task that implements the UDS Application up date
*
 * Function: UdsFlashProgramming_main
 * Input: 	RTOS parameters (none)
 * Return: 	none
 * Notes: 	Execute check for received messages for flash processing
 */
void UdsFlashProgramming_main(void * argument)
{
	TickType_t waitTime = IDLE_WAIT_TIME_MS;
	int ret = STATUS_SUCCESS;

	UdsFlashProgramming_BufferPoolInit();

	FL_message_queue = xQueueCreate( 10, sizeof( fl_message_t ) );
	if( FL_message_queue == 0 )
	{
		// Queue was not created and must not be used.
		// TODO: add error handling
		while(1) {

		}
	}

	ret = FLASH_DRV_Init(&Flash1_InitConfig0, &flashSSDConfig);
	if (ret != STATUS_SUCCESS){
		// TODO: handle error
		while(1) {

		}
	}

	while(1)
	{


		// wait on message
		if (xQueueReceive(FL_message_queue, &messageIn, waitTime ) )
		{
			// message received
			switch(messageIn.ID)
			{
				case FL_MESS_ADDRESS:
					addressStart = messageIn.payload.address.start_address;
					addressCurrent = addressStart;
					break;

				case FL_MESS_ERASE:
					currentState = FL_STATE_ERASE;
					break;

				case FL_MESS_DATA:
					dataBufferTowrite = messageIn.payload.data.data_buffer;
					bytesToWrite = dataBufferTowrite->data_size;
					dataToWrite = dataBufferTowrite->data;
					currentState = FL_STATE_INIT;
					nextState = FL_STATE_WRITE;
					flashStart = xTaskGetTickCount();
					break;

				case FL_MESS_VERIFY:
					if ( currentState == FL_STATE_IDLE) {
						currentState = FL_STATE_VERIFY;
						addressCurrent = addressStart;
					} else {
						// TODO: for now place back in queue
						UdsFlashProgramming_SendMessage(&messageIn);
					}

					break;

				default:
					break;
			}
		}



		switch(currentState)
		{
			/*Default case */
			case FL_STATE_IDLE:
				waitTime = IDLE_WAIT_TIME_MS;
			break;
			/*Initialize the Memory unit*/
			case FL_STATE_INIT:
			    /* Always initialize the driver before calling other functions */
			    //ret = FLASH_DRV_Init(&Flash1_InitConfig0, &flashSSDConfig);
			    // address = flashSSDConfig.PFlashBase + (flashSSDConfig.PFlashSize/2);
			    //DEV_ASSERT(STATUS_SUCCESS == ret);
			    waitTime = NO_WAIT_TIME;
				currentState = nextState;
				break;
			/* Erase the data at the section */
			case FL_STATE_ERASE:
			{
				uint32_t size = FEATURE_FLS_PF_BLOCK_SECTOR_SIZE *(messageIn.payload.address.size/FEATURE_FLS_PF_BLOCK_SECTOR_SIZE + 1);

				//ret = FLASH_DRV_Init(&Flash1_InitConfig0, &flashSSDConfig);

				// TODO: address and size must be 16 bytes for P flash and 8 for D Flash
				// INterrupts must be disabled.
				flashEraseStart = xTaskGetTickCount();
				taskDISABLE_INTERRUPTS();
				ret = FLASH_DRV_EraseSector(&flashSSDConfig, messageIn.payload.address.start_address, size);
				if (ret != STATUS_SUCCESS){
					// TODO: handle failure case
					ret = FLASH_DRV_EraseSector(&flashSSDConfig, messageIn.payload.address.start_address, FEATURE_FLS_PF_BLOCK_SECTOR_SIZE);
				}
				taskENABLE_INTERRUPTS();
				flashEraseEnd = xTaskGetTickCount();
				flashEraseTime = flashEraseEnd - flashEraseStart;
				if (flashEraseTime < flashEraseMin ) flashEraseMin = flashEraseTime;
				if (flashEraseTime > flashEraseMax ) flashEraseMax = flashEraseTime;
				flashEraseTotal += (float)flashEraseTime;
				flashEraseNum += 1.0;
				flashEraseAve = flashEraseTotal/flashEraseNum;
				currentState = FL_STATE_IDLE;
			}
				break;
			/*Write some Data*/
			case FL_STATE_WRITE:
			{
				uint32_t size = FEATURE_FLS_PF_BLOCK_WRITE_UNIT_SIZE;
				if ( size > bytesToWrite)
				{
					size = bytesToWrite;
				}
				taskDISABLE_INTERRUPTS();
				ret = FLASH_DRV_Program(&flashSSDConfig, addressCurrent, size, dataToWrite);
				taskENABLE_INTERRUPTS();
				if (ret == STATUS_SUCCESS) {
					// decrement count and advance address and data pointers
					bytesToWrite -= size;
					dataToWrite += size;
					addressCurrent += size;
				} else {
					// TODO: handle failure case
				}

				if ( bytesToWrite == 0 ) {
					// TODO Send positive response

					// release buffer
					// DEBUG Hold on to buffer until verify
					//UdsFlashProgramming_ReturnBufferToPool(dataBufferTowrite);
					flashEnd = xTaskGetTickCount();
					flashTime = flashEnd-flashStart;
					if (flashTime < flashMin ) flashMin = flashTime;
					if (flashTime > flashMax ) flashMax = flashTime;
					flashTotal += (float)flashTime;
					flashNum += 1.0;
					flashAve = flashTotal/flashNum;

					currentState = FL_STATE_IDLE;
				}
			}
				break;
			/*Check the data at the block we wrote */
			case FL_STATE_VERIFY:
			{
				// DEBUG validate contents
				// Real code will use CRC
				// Brute force way
				uint16_t errorCount = 0;
				uint8_t * flashData = (uint8_t*)addressStart;
				dataToWrite = dataBufferTowrite->data;

				for(int i=0;i<dataBufferTowrite->data_size;i++)
				{
					if(flashData[i] != dataToWrite[i]) {
						errorCount++;
					}
				}
				//printf("DEBUG: Verify err cnt %d\n", errorCount);

#if 0			// Not sure it is working
				uint32_t failedAddress = 0;

			    ret = FLASH_DRV_Init(&Flash1_InitConfig0, &flashSSDConfig);
				FLASH_DRV_ProgramCheck(&flashSSDConfig, addressStart, dataBufferTowrite->data_size, dataBufferTowrite->data, &failedAddress, 0x01);
				if ( failedAddress != 0 ) {
					FLASH_DRV_ProgramCheck(&flashSSDConfig, addressStart, dataBufferTowrite->data_size, dataBufferTowrite->data, &failedAddress, 0x02);
				}
#endif

				// DEBUG release buffer should be released in write
				UdsFlashProgramming_ReturnBufferToPool(dataBufferTowrite);
				currentState = FL_STATE_IDLE;
			}
				break;

			case FL_STATE_ABORT:
				// do any clean up required that can't be done in command parsing above
				break;
			default:
				currentState = FL_STATE_IDLE;
				break;
		}
	}
}



/* API call to send message to flashloader task
*
 * Function: UdsFlashProgramming_SendMessage
 * Input: 	message - message to send
 * Return: 	0 if success, 1 if message couldn't be set
 * Notes: 	The message is copied upon success
 */
int UdsFlashProgramming_SendMessage(fl_message_t* message)
{
	int ret_val = 1; // assume failure

	if(FL_message_queue != 0) {
		if (xQueueSend( FL_message_queue, message, 0 ) == pdTRUE) {
			ret_val = 0;
		}
	}
	return ret_val;
}


/* API call to initialize buffer pool
*
 * Function: UdsFlashProgramming_BufferPoolInit
 * Input: 	none
 * Return: 	none
 * Notes:
 */
static void UdsFlashProgramming_BufferPoolInit ( void )
{
	for (int i=0; i <BUFFERS_IN_POOL; i++) {
		bufferPoolFree[i] = BUFFER_FREE;
		bufferPool[i].buffer_size = BUFFER_SIZE;
		bufferPool[i].data_size = 0;
		bufferPool[i].status = 0;
		bufferPool[i].data = &(bufferPoolData[i*BUFFER_SIZE]);
	}

	bufferPoolInitialized = 1;
}

/* API call to get buffer from buffer pool
*
 * Function: UdsFlashProgramming_GetBufferFromPool
 * Input: 	none
 * Return: 	pointer to buffer or NULL if none
 * Notes:
 */
data_buffer_t * UdsFlashProgramming_GetBufferFromPool ( void )
{
	data_buffer_t * buffer = NULL;
	if (bufferPoolInitialized) {
		for (int i=0; i <BUFFERS_IN_POOL; i++) {
			if ( bufferPoolFree[i] == BUFFER_FREE ) {
				bufferPoolFree[i] = BUFFER_INUSE;
				buffer = &bufferPool[i];
				bufferPool[i].data_size = 0;
				bufferPool[i].status = 0;
			}
		}
	}

	return buffer;
}

/* API call to return buffer to buffer pool
*
 * Function: UdsFlashProgramming_ReturnBufferToPool
 * Input: 	pointer to buffer to return
 * Return: 	none
 * Notes:
 */
void UdsFlashProgramming_ReturnBufferToPool ( data_buffer_t * buffer )
{
	if (bufferPoolInitialized) {
		for (int i=0; i <BUFFERS_IN_POOL; i++) {
			if ( &bufferPool[i] == buffer ) {
				bufferPoolFree[i] = BUFFER_FREE;
			}
		}
	}
}
