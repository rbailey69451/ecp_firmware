/*
 * flashLoader.h
 *
 *  Created on: Jul 23, 2019
 *      Author: jcrannell-ash
 */

#ifndef SRC_UDSFLASHPROGRAMMING_H_
#define SRC_UDSFLASHPROGRAMMING_H_

/* Data buffer pool */
typedef struct data_buffer {
	int buffer_size;		/* size of actual buffer in bytes */
	int data_size;			/* size of actual data in buffer in bytes */
	unsigned int status;    /* status of buffer */
	char * data;			/* pointer to actual data buffer */
}data_buffer_t;


/* message */
typedef enum FL_MESSAGE_ID {
	FL_MESS_ADDRESS = 0,
	FL_MESS_DATA = 1,			/* message with data to write */
	FL_MESS_ERASE = 2,
	FL_MESS_ABORT = 3,

} eFL_MESSAGE_ID_t;

typedef struct fl_mess_addres {
	uint32_t start_address;
} fl_mess_addres_t;

typedef struct fl_mess_data {
	data_buffer_t * data_buffer;
} fl_mess_data_t;

typedef struct fl_message {
	eFL_MESSAGE_ID_t ID;
	union {
		fl_mess_data_t data;
		fl_mess_addres_t address;
	}payload;

} fl_message_t;

void FlashLoader_main(void * argument);

int flashloader_SendMessage(fl_message_t* message);

void flashloader_ReturnBufferToPool ( data_buffer_t * buffer );
data_buffer_t * flashloader_GetBufferFromPool ( void );


uint16_t flashloader_GetSeed( void );
uint8_t  flashloader_CheckKey( uint16_t Key );
uint8_t  flashloader_isLocked( void );


#endif /* SRC_UDSFLASHPROGRAMMING_H_ */
