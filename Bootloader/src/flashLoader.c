/*
 * flashLoader.c
 *
 *  Created on: Jul 23, 2019
 *      Author: jcrannell-ash
 */

#include "flashloader.h"
#include <FreeRTOS.h>
#include <queue.h>

/* local variables */
/* Data buffer pool */
#define BUFFER_SIZE 4096
#define BUFFERS_IN_POOL	2
static char buffer_pool[ BUFFER_SIZE * BUFFERS_IN_POOL ];


/* message */
static QueueHandle_t FL_message_queue = 0;



/* RTOS task that implements the UDS Application up date
*
 * Function: FlashLoader_main
 * Input: 	RTOS parameters (none)
 * Return: 	none
 * Notes: 	Execute ISO-TP polling and check for received messages
 */
void FlashLoader_main(void * argument)
{

	FL_message_queue = xQueueCreate( 10, sizeof( fl_message_t ) );
		if( FL_message_queue == 0 )
		{
			// Queue was not created and must not be used.
			// TODO: add error handling
		}


	while(1)
	{

		// wait on message

		vTaskDelay(5000);
	}
}



/* API call to send message to flashloader task
*
 * Function: fl_send_message
 * Input: 	message - message to send
 * Return: 	0 if success, 1 if message couldn't be set
 * Notes: 	The message is copied upon success
 */
int fl_send_message(fl_message_t* message)
{
	int ret_val = 1; // assume failure

	if(!FL_message_queue) {
		if (xQueueSend( FL_message_queue, message, 0 ) == pdTRUE) {
			ret_val = 0;
		}
	}
	return ret_val;
}
