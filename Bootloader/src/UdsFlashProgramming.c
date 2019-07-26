/*
 * flashLoader.c
 *
 *  Created on: Jul 23, 2019
 *      Author: jcrannell-ash
 */

#include <stdint.h>
#include <stdio.h> //debug
#include <string.h>

#include "UdsFlashPrograming.h"
#include "flash_driver.h"
#include "flash1.h"
/* Free rtos includes */
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"


/* local variables */
/* Data buffer pool */
#define BUFFER_SIZE 256
#define BUFFERS_IN_POOL	2
#define BUFFER_FREE   1
#define BUFFER_INUSE  0
static data_buffer_t bufferPool[BUFFERS_IN_POOL];
static char bufferPoolData[ BUFFER_SIZE * BUFFERS_IN_POOL ];
static char bufferPoolFree[BUFFERS_IN_POOL];
static char bufferPoolInitialized = 0;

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
static uint32_t addressCurrent = 0x00040000;
static data_buffer_t * dataBufferTowrite = NULL;
static fl_state_t currentState = FL_STATE_IDLE;
static fl_state_t nextState = FL_STATE_IDLE;


/* TEST DATA */
#define TEST_DATA_SIZE 100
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
 90,91,92,93,94,95,96,97,98,99
};

/* message */
static QueueHandle_t FL_message_queue = 0;
static fl_message_t messageIn;


/* static functions */
static void flashloader_BufferPoolInit ( void );
static uint16_t flashloader_genKey(uint16_t Seed);

/* RTOS task that implements the UDS Application up date
*
 * Function: FlashLoader_main
 * Input: 	RTOS parameters (none)
 * Return: 	none
 * Notes: 	Execute ISO-TP polling and check for received messages
 */
void FlashLoader_main(void * argument)
{
	TickType_t waitTime = IDLE_WAIT_TIME_MS;

	flashloader_BufferPoolInit();

	FL_message_queue = xQueueCreate( 10, sizeof( fl_message_t ) );
		if( FL_message_queue == 0 )
		{
			// Queue was not created and must not be used.
			// TODO: add error handling
		}

		// TEST code
		fl_message_t testMessage;
		data_buffer_t * testBuffer = flashloader_GetBufferFromPool();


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

		flashloader_SendMessage(&testMessage);

		testMessage.ID = FL_MESS_DATA;
		testMessage.payload.data.data_buffer = testBuffer;

		flashloader_SendMessage(&testMessage);

		// *** end TEST code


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
					break;

				case FL_MESS_DATA:
					dataBufferTowrite = messageIn.payload.data.data_buffer;
					currentState = FL_STATE_INIT;
					nextState = FL_STATE_WRITE;
					break;

				default:
					break;
			}
		}


		int ret = STATUS_SUCCESS;
		static uint8_t checkData[200];

		switch(currentState)
		{
			/*Default case */
			case FL_STATE_IDLE:
				waitTime = IDLE_WAIT_TIME_MS;
			break;
			/*Initialize the Memory unit*/
			case FL_STATE_INIT:
			    /* Always initialize the driver before calling other functions */
			    ret = FLASH_DRV_Init(&Flash1_InitConfig0, &flashSSDConfig);
			    // address = flashSSDConfig.PFlashBase + (flashSSDConfig.PFlashSize/2);
			    //DEV_ASSERT(STATUS_SUCCESS == ret);
			    waitTime = NO_WAIT_TIME;
				currentState = nextState;
				break;
			/* Erase the data at the section */
			case FL_STATE_ERASE:
				ret = FLASH_DRV_EraseSector(&flashSSDConfig, addressStart, FEATURE_FLS_PF_BLOCK_SECTOR_SIZE);
				currentState = FL_STATE_IDLE;
				break;
			/*Write some Data*/
			case FL_STATE_WRITE:
				ret = FLASH_DRV_Program(&flashSSDConfig, addressStart, FEATURE_FLS_PF_BLOCK_WRITE_UNIT_SIZE, tempData);
				currentState = FL_STATE_IDLE;
				break;
			/*Check the data at the block we wrote */
			case FL_STATE_VERIFY:
				for(int i=0;i<200;i++)
				{
					checkData[i] = 0;
				}
				memcpy(checkData,(void *)addressStart,200);
				currentState = FL_STATE_IDLE;
				break;
			case FL_STATE_ABORT:
				// do any clean up required that can't be done in command parsing above
				break;
			default:
				currentState = FL_STATE_IDLE;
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
 * Function: flashloader_SendMessage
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


/* API call to initialize buffer pool
*
 * Function: flashloader_BufferPoolInit
 * Input: 	none
 * Return: 	none
 * Notes:
 */
static void flashloader_BufferPoolInit ( void )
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
 * Function: flashloader_GetBufferFromPool
 * Input: 	none
 * Return: 	pointer to buffer or NULL if none
 * Notes:
 */
data_buffer_t * flashloader_GetBufferFromPool ( void )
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
 * Function: flashloader_ReturnBufferToPool
 * Input: 	pointer to buffer to return
 * Return: 	none
 * Notes:
 */
void flashloader_ReturnBufferToPool ( data_buffer_t * buffer )
{
	if (bufferPoolInitialized) {
		for (int i=0; i <BUFFERS_IN_POOL; i++) {
			if ( &bufferPool[i] == buffer ) {
				bufferPoolFree[i] = BUFFER_FREE;
			}
		}
	}
}

/* API call to generate the key from a Seed
*
 * Function: flashloader_genKey
 * Input: 	seed
 * Return: 	Key
 * Notes:
 */
static uint16_t flashloader_genKey(uint16_t Seed)
{
	// TODO add Key generation here
	// Requirement DPRS 2149 unique Security formula

	return Seed+1;
}


/* API call to return a Seed
*
 * Function: flashloader_GetSeed
 * Input: 	none
 * Return: 	2 byte random number
 * Notes: a seed of zero indicates programming is unlocked
 */

uint16_t flashloader_GetSeed( void )
{

	if (ProgrammingIsLocked)
	{ // generate key
		lastSeedSent ++;
	} else {
		// Requirement UDS-649
		return 0;
	}

	return lastSeedSent;
}

/* API call to validate key
*
 * Function: flashloader_CheckKey
 * Input: 	key to be validated
 * Return: 	0 if valid, 1 if invalid
 * Notes:
 */
uint8_t  flashloader_CheckKey( uint16_t Key )
{
	uint8_t valid = 1;
	uint16_t internalKey = flashloader_genKey(lastSeedSent);

	// TODO uncomment out test when seed and key are working, for now unlock
	// requirement UDS-648
	// Requirements DPRS-1203, DPRS 1205
	// TDOD Requirement DPRS 2149 - store finger print of last tester to access
	// Requirement DPRS 1231, DPRS 1232, DPRS 1233, DPRS 1234, DPRS 1235, DPRS 1236
	//if (key == internalKey )
	{
		// valid key unlock for programming
		ProgrammingIsLocked = 0;
		valid = 0;
	}

	return valid;
}

/* API call to see if flashloader is locked
*
 * Function: flashloader_isLocked
 * Input: 	none
 * Return: 	1 if locked, 0 if unlocked
 * Notes:
 */
uint8_t  flashloader_isLocked( void )
{
	return ProgrammingIsLocked;
}
