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
#include "ECP_UDS.h"
#include "flash_driver.h"
#include "flash1.h"
/* Free rtos includes */
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
/* Debug */
#include "GPIO_Debug.h"

/* local variables */
/* Memory Access Index mapping */
typedef struct {
	MemoryAddressIndex index;
	uint32_t StartAddress;
	uint32_t Length;
	uint32_t FlashBlockSize;		// FEATURE_FLS_PF_BLOCK_SECTOR_SIZE for Program Flash and FEATURE_FLS_DF_BLOCK_SECTOR_SIZE for Data flash
}MemoryIndexMap;

#define MEMORY_INDEX_MAP_SIZE 1
// Start address and size must be based on sectors size of 4096 (0x1000)
MemoryIndexMap fl_MemoryIndexMap[1] = {
		// Logical Block Index				Start addr		Size			Flash erase sector Size
		{ MemoryAddressIndexApplication, 	0x00040000, 	0x00040000,		FEATURE_FLS_PF_BLOCK_SECTOR_SIZE},
};


/* Data buffer pool */
// TODO: Determine correct size for each buffer
#define BUFFER_SIZE 4094
#define BUFFERS_IN_POOL	1
#define BUFFER_FREE   1
#define BUFFER_INUSE  0
static data_buffer_t bufferPool[BUFFERS_IN_POOL];
static uint8_t bufferPoolData[ BUFFER_SIZE * BUFFERS_IN_POOL ] __attribute__((section(".buffer_ram")));
static uint8_t bufferPoolFree[BUFFERS_IN_POOL];
static uint8_t bufferPoolInitialized = 0;
SemaphoreHandle_t bufferMutex = NULL;

/* Seed and Key */
uint16_t lastSeedSent = 2019;
uint8_t  ProgrammingIsLocked = 1;

/* Declare a FLASH config struct which initialized by FlashInit, and will be used by all flash operations */
flash_ssd_config_t flashSSDConfig;

/* task control */
#define IDLE_WAIT_TIME_MS      pdMS_TO_TICKS(100)
#define WRITE_WAIT_TIME_MS     pdMS_TO_TICKS(5)
#define NO_WAIT_TIME           0

typedef enum fl_state {
	FL_STATE_IDLE = 0,
	FL_STATE_INIT = 1,
	FL_STATE_ERASE = 2,
	FL_STATE_WRITE = 3,
	FL_STATE_EXIT = 4,
	FL_STATE_CHECK_MEMORY = 5,
	FL_STATE_COMPATIBILITY = 6,
	FL_STATE_ABORT = 7,

} fl_state_t;

static uint32_t addressStart = 0;
static uint32_t addressCurrent = 0;
static uint32_t downloadBytesRequested = 0;
static uint32_t downloadBytesReceived = 0;
static uint32_t	transferBytesToWrite = 0;
static uint8_t * ptrToBufferData = NULL;
/* When writing to the Flash writes must be 8 bytes and address must be on 8 byte boundary
 * The transfer hold buffer is used to hold data if the data transfer is not a multiple of 8 bytes
 */
#define TRANSFER_HOLD_DATA_SIZE	8
static uint8_t transferHoldData[TRANSFER_HOLD_DATA_SIZE];
static bool transferHoldNotEmpty = false;
static uint8_t transferHoldSize = 0;
static uint8_t flashStatus = 0;			// see FlashStatusInformationBits_t
static uint32_t eraseAddress = 0;
static uint32_t eraseSize = 0;
static uint32_t eraseBlockSize = 0;
static uint8_t eraseAddressIndex = 0;
static bool eraseSurpressPPR = false;
static data_buffer_t * dataBufferTowrite = NULL;
static fl_state_t currentState = FL_STATE_IDLE;
static fl_state_t nextState = FL_STATE_IDLE;
static bool downloadActive = false;
static bool transferActive = false;
static uint8_t transferSequenceNumber;
static bool memoryCheckActive = false;
static bool memoryCheckComplete = false;


/* message */
static QueueHandle_t FL_message_queue = 0;
static fl_message_t messageIn;
static uint32_t numMessages = 0;


/* static functions */
static void UdsFlashProgramming_BufferPoolInit ( void );
static bool UdsFlashProgramming_GetMemoryMap( uint16_t index, uint32_t * startAddress, uint32_t * Length, uint32_t * blockSize);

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
			numMessages++;
			switch(messageIn.ID)
			{
				case FL_MESS_REQUEST_DOWNLOAD:
					// save start address and size
					// TODO: Does format need to be handled?
					// Data is expected to be uncompressed unencrypted, handled in UDS_parse()
					addressStart = messageIn.payload.reqDownload.start_address;
					addressCurrent = addressStart;
					downloadBytesRequested = messageIn.payload.reqDownload.size;
					downloadBytesReceived = 0;
					// clear any write error in status
					flashStatus &= ~WriteError;
					downloadActive = true;
					memoryCheckComplete = false;
					// reset transfer hold data
					transferHoldNotEmpty = false;
					transferHoldSize = 0;
					GPIO_DEBUG_FLASH_PROG_ALL_START;
					break;

				case FL_MESS_ERASE:
					// get start address and length to erase from memory map
					eraseAddressIndex = messageIn.payload.erase.index;
					if (UdsFlashProgramming_GetMemoryMap(eraseAddressIndex, &eraseAddress, &eraseSize, &eraseBlockSize)) {
						currentState = FL_STATE_ERASE;
					    waitTime = NO_WAIT_TIME;
						eraseSurpressPPR = messageIn.payload.erase.surpressPPR;
						// clear any erase error in status
						flashStatus &= ~EraseError;
						GPIO_DEBUG_FLASH_ERASE_ALL_START;
					} else {
						// TODO handle error condition
					}


					break;

				case FL_MESS_TRANSFER_DATA:
					if( downloadActive && !UdsFlashProgramming_DownloadComplete()) {
						dataBufferTowrite = messageIn.payload.data.data_buffer;
						transferBytesToWrite = dataBufferTowrite->data_size;
						ptrToBufferData = dataBufferTowrite->data;
						transferSequenceNumber = messageIn.payload.data.sequenceNumber;
						currentState = FL_STATE_INIT;
						nextState = FL_STATE_WRITE;
						transferActive = true;
					} else {
						// TODO: handle failure case, either no download requested, or more data than requested
						// NOTE: shouldn't get here due to condition handling in ECP_UDS.c::UDS_parse()
					}
					break;

				case FL_MESS_TRANSFER_EXIT:
					downloadActive = false;
					currentState = FL_STATE_EXIT;
					break;

				case FL_MESS_CHECK:
					if ( currentState == FL_STATE_IDLE) {
						currentState = FL_STATE_CHECK_MEMORY;
						memoryCheckActive = true;
					} else {
						// TODO: for now place back in queue
						UdsFlashProgramming_SendMessage(&messageIn);
					}

					break;

				case F_MESS_COMPATIBILITY:
					if ( currentState == FL_STATE_IDLE) {
						currentState = FL_STATE_COMPATIBILITY;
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
				uint32_t size = eraseBlockSize;
				// TODO: address and size must be 16 bytes for P flash and 8 for D Flash
				// INterrupts must be disabled.
				INT_SYS_DisableIRQGlobal();
				GPIO_DEBUG_FLASH_ERASE_SECTOR_START;
				ret = FLASH_DRV_EraseSector(&flashSSDConfig, eraseAddress, size);
				GPIO_DEBUG_FLASH_ERASE_SECTOR_END;
				INT_SYS_EnableIRQGlobal();
				eraseAddress += size;
				eraseSize -= size;
				if (ret != STATUS_SUCCESS){
					// Indicate failure in Flash erase
					flashStatus |= EraseError;
					// terminate Erase by seting the size to zero
					eraseSize = 0;
				}

				if ( eraseSize == 0x00) {
					GPIO_DEBUG_FLASH_ERASE_ALL_END;
					if ((flashStatus & EraseError) != 0 ) {
						// UDS 1014 - negative response with generalProgrammingFailure if error detected during erase/write.
						NegativeResponseMessage(TransferData, GeneralPromgrammingFailure);
					} else if (!eraseSurpressPPR) {
						// Positive response status table 65 in A0010023099_2018_07
						uint8_t status[2];
						status[0] = SuccessfullyRunToCompletion;
						status[1] = eraseAddressIndex;
						PositiveResponseMessageRoutineControl(StartRoutinePPR, RoutineEraseMemory, status, sizeof(status));
					}
					// TODO: Need to set memory bit to erased
					currentState = FL_STATE_IDLE;
				}
			}
				break;
			/*Write some Data*/
			case FL_STATE_WRITE:
			{
				uint32_t sizeToWrite = FEATURE_FLS_PF_BLOCK_WRITE_UNIT_SIZE;
				uint32_t transferBytesWritten = FEATURE_FLS_PF_BLOCK_WRITE_UNIT_SIZE;
				uint8_t * ptrDataToWrite = NULL;
				if ( sizeToWrite > transferBytesToWrite)
				{
					// Not enough data to write to Flash
					// place data in hold register and wait to see if there if more data
					sizeToWrite = transferBytesToWrite;
					memcpy(transferHoldData, ptrToBufferData, sizeToWrite);
					transferHoldNotEmpty = true;
					transferHoldSize = sizeToWrite;
					sizeToWrite = 0;
					transferBytesToWrite = 0;
					transferBytesWritten = 0;
				} else if (transferHoldNotEmpty) {
					// there is Data on hold from last transfer
					transferBytesWritten = FEATURE_FLS_PF_BLOCK_WRITE_UNIT_SIZE - transferHoldSize;
					memcpy(&transferHoldData[transferHoldSize], ptrToBufferData, transferBytesWritten);
					ptrDataToWrite = transferHoldData;
					ptrToBufferData += transferBytesWritten;
					sizeToWrite = FEATURE_FLS_PF_BLOCK_WRITE_UNIT_SIZE;
					// reset hold buffer
					transferHoldNotEmpty = false;
					transferHoldSize = 0;
				} else {
					// write data from buffer
					transferBytesWritten = sizeToWrite;
					ptrDataToWrite = ptrToBufferData;
					ptrToBufferData += transferBytesWritten;
				}

				// When ptrDataToWrite == NULL it means that there was a partial buffer
				// No data will be written, but it is a SUCCESS so set ret value accordingly
				ret = STATUS_SUCCESS;
				if ( ptrDataToWrite != NULL) {
					INT_SYS_DisableIRQGlobal();
					GPIO_DEBUG_FLASH_PROG_PHASE_START;
					ret = FLASH_DRV_Program(&flashSSDConfig, addressCurrent, sizeToWrite, ptrDataToWrite);
					GPIO_DEBUG_FLASH_PROG_PHASE_END;
					INT_SYS_EnableIRQGlobal();
				}


				if (ret == STATUS_SUCCESS) {
					// decrement count and advance address and data pointers
					transferBytesToWrite -= transferBytesWritten;
					addressCurrent += sizeToWrite;
				} else {
					// Indicate failure in Flash write
					flashStatus |= WriteError;
					// terminate transfer by setting bytes to 0
					transferBytesToWrite = 0;
				}

				if ( transferBytesToWrite == 0 ) {
					downloadBytesReceived += dataBufferTowrite->data_size;
					// release buffer
					UdsFlashProgramming_ReturnBufferToPool(dataBufferTowrite);

					// Send response

					if ( (flashStatus & WriteError) != 0 ) {
						// UDS 1014 - negative response with generalProgrammingFailure if error detected during erase/write.
						NegativeResponseMessage(TransferData, GeneralPromgrammingFailure);
					} else {
						PositiveResponseMessageTransferData(transferSequenceNumber, NULL , 0);
					}

					transferActive = false;
					currentState = FL_STATE_IDLE;
				}
			}
				break;

			case FL_STATE_EXIT:
			{
				/* Do any clean up from download */
				if (transferHoldNotEmpty) {
					// still data to write to Flash
					uint32_t sizeToWrite = FEATURE_FLS_PF_BLOCK_WRITE_UNIT_SIZE - transferHoldSize;
					// set reset of buffer to FF
					memset(&transferHoldData[transferHoldSize], 0xFF, sizeToWrite);
					sizeToWrite = FEATURE_FLS_PF_BLOCK_WRITE_UNIT_SIZE;
					INT_SYS_DisableIRQGlobal();
					GPIO_DEBUG_FLASH_PROG_PHASE_START;
					ret = FLASH_DRV_Program(&flashSSDConfig, addressCurrent, sizeToWrite, transferHoldData);
					GPIO_DEBUG_FLASH_PROG_PHASE_END;
					INT_SYS_EnableIRQGlobal();

					if (ret != STATUS_SUCCESS) {
						// Indicate failure in Flash write
						flashStatus |= WriteError;
					}

					transferHoldSize = 0;
					transferHoldNotEmpty = false;
				}
				// TODO: mark memory status as unerased
				downloadActive = false;
				currentState = FL_STATE_IDLE;
				// end of download
				GPIO_DEBUG_FLASH_PROG_ALL_END;
			}
				break;

			case FL_STATE_CHECK_MEMORY:
			/*Check the data at the block we wrote */
			{
				// TODO implement check memory state.  need CRC and Signature

				// DEBUG validate contents
				// Real code will use CRC
				// Brute force way
				// make error count static so it won't be optimized out
				static uint16_t errorCount = 0;
				uint8_t * flashData = (uint8_t*)messageIn.payload.reqDownload.start_address;
				ptrToBufferData = dataBufferTowrite->data;

				for(int i=0;i<dataBufferTowrite->data_size;i++)
				{
					if(flashData[i] != ptrToBufferData[i]) {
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

				memoryCheckActive = false;
				memoryCheckComplete = true;
				currentState = FL_STATE_IDLE;
			}
				break;

			case FL_STATE_COMPATIBILITY:

				// TODO implement compatibility state.  Question would this be better as a callable function?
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


/* API call to see if flashProgramming is busy
*
 * Function: UdsFlashProgramming_Busy
 * Input: 	None
 * Return: 	0 if idle, 1 busy
 * Notes:
 */
bool UdsFlashProgramming_Busy( void )
{
	return ( currentState != FL_STATE_IDLE );
}

/* API call to see if download is active
*
 * Function: UdsFlashProgramming_DownloadActive
 * Input: 	None
 * Return: 	0 if idle, 1 Download Active
 * Notes:
 */
bool UdsFlashProgramming_DownloadActive( void )
{
	return downloadActive;
}

/* API call to see if Download is complete
*
 * Function: UdsFlashProgramming_DownloadComplete
 * Input: 	None
 * Return: 	0 if not complete, 1 if download complete
 * Notes:
 */
bool UdsFlashProgramming_DownloadComplete( void )
{
	return (downloadBytesRequested == downloadBytesReceived);

}

/* API call to see if transfer is complete
*
 * Function: UdsFlashProgramming_TransferComplete
 * Input: 	None
 * Return: 	0 if not complete, 1 if download complete
 * Notes:
 */
bool UdsFlashProgramming_TransferComplete( void )
{
	return (transferBytesToWrite == 0);

}

/* API call to see if transfer is active
*
 * Function: UdsFlashProgramming_TransferActive
 * Input: 	None
 * Return: 	0 if idle, 1 Transfer Active
 * Notes:
 */

bool UdsFlashProgramming_TransferActive( void )
{
	return transferActive;
}

/* API call to see if memory check is active
*
 * Function: UdsFlashProgramming_memoryCheckActive
 * Input: 	None
 * Return: 	0 if idle, 1 memory check Active
 * Notes:
 */

bool UdsFlashProgramming_MemoryCheckActive( void )
{
	return memoryCheckActive;
}

/* API call to see if memory Check is complete
*
 * Function: UdsFlashProgramming_memoryCheckComplete
 * Input: 	None
 * Return: 	0 if idle, 1 memorycCheck complete
 * Notes:
 */

bool UdsFlashProgramming_MemoryCheckComplete( void )
{
	return memoryCheckComplete;
}

/* API call to see if erase is complete
*
 * Function: UdsFlashProgramming_EraseComplete
 * Input: 	None
 * Return: 	0 if not complete, 1 if Erase complete
 * Notes:
 */
bool UdsFlashProgramming_EraseComplete( void )
{
	return (eraseSize == 0);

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
			// TODO use task delay to give UdsFlashProgram task chance to run and process message
			vTaskDelay(1);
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
	bufferMutex = xSemaphoreCreateMutex();
	if (bufferMutex != NULL ) {
		for (int i=0; i <BUFFERS_IN_POOL; i++) {
			bufferPoolFree[i] = BUFFER_FREE;
			bufferPool[i].buffer_size = BUFFER_SIZE;
			bufferPool[i].data_size = 0;
			bufferPool[i].status = 0;
			bufferPool[i].data = &(bufferPoolData[i*BUFFER_SIZE]);
		}

		bufferPoolInitialized = 1;
	}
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
		if (xSemaphoreTake(bufferMutex, 1000) == pdTRUE ) {
			for (int i=0; i <BUFFERS_IN_POOL; i++) {
				if ( bufferPoolFree[i] == BUFFER_FREE ) {
					bufferPoolFree[i] = BUFFER_INUSE;
					buffer = &bufferPool[i];
					bufferPool[i].data_size = 0;
					bufferPool[i].status = 0;
				}
			}
			xSemaphoreGive(bufferMutex);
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
		if (xSemaphoreTake(bufferMutex, 1000) == pdTRUE ) {
			for (int i=0; i <BUFFERS_IN_POOL; i++) {
				if ( &bufferPool[i] == buffer ) {
					bufferPoolFree[i] = BUFFER_FREE;
				}
			}
			xSemaphoreGive(bufferMutex);
		}
	}
}

/* API call to get memory start address and length from memoryAddressIndex
*
 * Function: UdsFlashProgramming_GetMemoryMap
 * Input: 	memory address index
 * Return: 	1 if valid index, startAddress and Length return, 0 if index is invalid startAddress and Length unchanged
 * Notes:
 */
static bool UdsFlashProgramming_GetMemoryMap( uint16_t index, uint32_t * startAddress, uint32_t * Length, uint32_t * blockSize)
{
	bool found = false;

	for (int i=0; i < MEMORY_INDEX_MAP_SIZE; i++ ) {
		if (fl_MemoryIndexMap[i].index == index) {
			if (startAddress != NULL ) *startAddress = fl_MemoryIndexMap[i].StartAddress;
			if (Length != NULL) *Length = fl_MemoryIndexMap[i].Length;
			if (blockSize != NULL ) *blockSize = fl_MemoryIndexMap[i].FlashBlockSize;
			found = true;
			break;
		}
	}

	return found;
}
