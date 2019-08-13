/*
 * flashLoader.h
 *
 *  Created on: Jul 23, 2019
 *      Author: jcrannell-ash
 */

#ifndef SRC_UDSFLASHPROGRAMMING_H_
#define SRC_UDSFLASHPROGRAMMING_H_
#include <stdbool.h>

/* Memory Address Index*/
typedef enum  {
	MemoryAddressIndexApplication = 0,
	MemoryAddressIndexIvalid = 0xFF,
}MemoryAddressIndex;

/* Data buffer pool */
typedef struct data_buffer {
	uint16_t buffer_size;	/* size of actual buffer in bytes */
	uint16_t data_size;		/* size of actual data in buffer in bytes */
	uint16_t status;    	/* status of buffer */
	uint8_t * data;			/* pointer to actual data buffer */
}data_buffer_t;


/* message */
typedef enum FL_MESSAGE_ID {
	FL_MESS_REQUEST_DOWNLOAD = 0,
	FL_MESS_TRANSFER_DATA = 1,			/* message with data to write */
	FL_MESS_ERASE = 2,
	FL_MESS_ABORT = 3,
	FL_MESS_CHECK = 4,
	FL_MESS_TRANSFER_EXIT = 5,

} eFL_MESSAGE_ID_t;

typedef struct  {
	uint32_t start_address;
	uint32_t size;
	uint16_t format;
} fl_mess_req_download_t;

typedef struct {
	MemoryAddressIndex index;
	bool surpressPPR;
}fl_mess_erase_t;

typedef struct  {
	uint8_t  sequenceNumber;
	data_buffer_t * data_buffer;
} fl_mess_data_t;

typedef struct  {
	eFL_MESSAGE_ID_t ID;
	union {
		fl_mess_data_t data;
		fl_mess_req_download_t reqDownload;
		fl_mess_erase_t erase;
	}payload;

} fl_message_t;

void UdsFlashProgramming_main(void * argument);

int UdsFlashProgramming_SendMessage(fl_message_t* message);
bool UdsFlashProgramming_Busy( void );
bool UdsFlashProgramming_DownloadActive( void );
bool UdsFlashProgramming_DownloadComplete( void );
bool UdsFlashProgramming_TransferActive( void );
bool UdsFlashProgramming_TransferComplete( void );
bool UdsFlashProgramming_VerifyActive( void );
bool UdsFlashProgramming_EraseComplete( void );

void UdsFlashProgramming_ReturnBufferToPool ( data_buffer_t * buffer );
data_buffer_t * UdsFlashProgramming_GetBufferFromPool ( void );

#endif /* SRC_UDSFLASHPROGRAMMING_H_ */
