/*
 * flashLoader.h
 *
 *  Created on: Jul 23, 2019
 *      Author: jcrannell-ash
 */

#ifndef SRC_FLASHLOADER_H_
#define SRC_FLASHLOADER_H_

/* Data buffer pool */
typedef struct data_buffer {
	int buffer_size;		/* size of actual buffer in bytes */
	int data_size;			/* size of actual data in buffer in bytes */
	unsigned int status;    /* status of buffer */
	char * data;			/* pointer to actual data buffer */
}data_buffer_t;


/* message */
typedef enum FL_MESSAGE_ID {
	FL_MESS_0 = 0,
	FL_MESS_1 = 1,
	FL_MESS_4K = 5,			/* message with 4K block to write */

} eFL_MESSAGE_ID_t;

typedef struct fl_mess_4k_data {
	int starting_address;
	data_buffer_t * data_buffer;

} fl_mess_4k_data_t;

typedef struct fl_message {
	eFL_MESSAGE_ID_t ID;
	union {
		fl_mess_4k_data_t mess_4k;
	}payload;

} fl_message_t;

void FlashLoader_main(void * argument);

int flashloader_SendMessage(fl_message_t* message);


#endif /* SRC_FLASHLOADER_H_ */
