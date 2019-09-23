/*
 * isotp_link.c
 *
 *  Created on: Sep 11, 2019
 *      Author: jott
 */

#include "isotp_link.h"
#include "ECP_UDS.h"
#include "CAN1.h"
#include "CAN2.h"



// Flash-1028: The Flashloader shall provide a diagnostic communication input buffer size of at least 4094 Byte.
#define PHYSICAL_RECEIVE_BUFFER_SIZE 4096
#define PHYSICAL_SEND_BUFFER_SIZE 256
#define FUNCTIONAL_BUFFER_SIZE 8

/*--Global Variables--*/
/* Alloc IsoTpLink statically in RAM */
IsoTpLink g_phylink, g_funclink;
IsoTpLink g_Can2PtoC1Link, g_Can2PtoC2Link;

/* manage buffer space locally and allow access to buffer pointer and size through access functions */
/* Allocate send and receive buffer statically in RAM */
static uint8_t isotpPhyRecvBuf[PHYSICAL_RECEIVE_BUFFER_SIZE] __attribute__((section(".buffer_ram")));
static uint8_t isotpPhySendBuf[PHYSICAL_SEND_BUFFER_SIZE] __attribute__((section(".buffer_ram")));

/* currently functional addressing is not supported with multi-frame messages */
static uint8_t isotpFuncRecvBuf[FUNCTIONAL_BUFFER_SIZE] __attribute__((section(".buffer_ram")));
static uint8_t isotpFuncSendBuf[FUNCTIONAL_BUFFER_SIZE] __attribute__((section(".buffer_ram")));

/* CAN 2 link buffers */
/* Parent
 * 	- child 1 link
 * 	  - receive buffer - isotpCan2SmallBuf1
 * 	  - send Buffer    - isotpCan2LargeBuf
 * 	- child 2 link
 * 	  - receive buffer - isotpCan2SmallBuf2
 * 	  - send Buffer    - isotpCan2LargeBuf
 * Child (1 or 2)
 *  - receive buffer   - isotpCan2LargeBuf
 *  - send buffer      - isotpCan2SmallBuf1
 *
 */
static uint8_t isotpCan2LargeBuf[PHYSICAL_RECEIVE_BUFFER_SIZE] __attribute__((section(".buffer_ram")));
static uint8_t isotpCan2SmallBuf1[PHYSICAL_SEND_BUFFER_SIZE] __attribute__((section(".buffer_ram")));
static uint8_t isotpCan2SmallBuf2[PHYSICAL_SEND_BUFFER_SIZE] __attribute__((section(".buffer_ram"))); // used by parent to receive from child1

/* buffer semaphore to serialize access to buffers that need it */
SemaphoreHandle_t xIsotpPhySendBufSemaphore = NULL;





/* mSec timer for isotp */
#define mainmMtimerPeriod pdMS_TO_TICKS( 1 )
static uint32_t msTimer_time;

void prvMsTimerCallback( TimerHandle_t mstimer )
{
	msTimer_time++;
}


ECP_Role_t getECPRole(void)
{
	// until we know just make sure correct one is returned
	return ECP_PARENT;
	//return ECP_CHILD_1;
	//return ECP_CHILD_2;

}

/*
 *
 */

void	isotpInit() {

	ECP_Role_t myRole = getECPRole();

	// create semaphore, null check on use
	xIsotpPhySendBufSemaphore = xSemaphoreCreateMutex();

	// Initialize the isotp links

	// Links
	// ECP_PARENT
	//  - Physical Link		- CAN1
	//  - Functional Link	- CAN1
	//  - CHILD1 Link 		- CAN2
	//  - CHILD2 Link 		- CAN2
	// CHILD
	//  - PARENT			- CAN2

	uint8_t *sendBuf;
	uint8_t *recvBuf;
	if (myRole == ECP_PARENT) {
		// Physical link
		sendBuf = UDS_GetIsotpLinkSendBuf(&g_phylink);
		recvBuf = UDS_GetIsotpLinkRecvBuf(&g_phylink);
		isotp_init_link(&g_phylink, PhyCanRspID,
						sendBuf, UDS_GetIsotpLinkSendBufSize(&g_phylink),
						recvBuf, UDS_GetIsotpLinkRecvBufSize(&g_phylink));
		UDS_ReturnIsotpLinkSendBuf(&g_phylink);
		UDS_ReturnIsotpLinkRecvBuf(&g_phylink);

		// function link
		sendBuf = UDS_GetIsotpLinkSendBuf(&g_funclink);
		recvBuf = UDS_GetIsotpLinkRecvBuf(&g_funclink);
		isotp_init_link(&g_funclink, PhyCanRspID,
						sendBuf, UDS_GetIsotpLinkSendBufSize(&g_funclink),
						recvBuf, UDS_GetIsotpLinkRecvBufSize(&g_funclink));
		UDS_ReturnIsotpLinkSendBuf(&g_funclink);
		UDS_ReturnIsotpLinkRecvBuf(&g_funclink);

		// Can2 parent to child1 link
		sendBuf = UDS_GetIsotpLinkSendBuf(&g_Can2PtoC1Link);
		recvBuf = UDS_GetIsotpLinkRecvBuf(&g_Can2PtoC1Link);
		isotp_init_link(&g_Can2PtoC1Link, PARENT_CHILD1_ID,
						sendBuf, UDS_GetIsotpLinkSendBufSize(&g_Can2PtoC1Link),
						recvBuf, UDS_GetIsotpLinkRecvBufSize(&g_Can2PtoC1Link));
		UDS_ReturnIsotpLinkSendBuf(&g_Can2PtoC1Link);
		UDS_ReturnIsotpLinkRecvBuf(&g_Can2PtoC1Link);

		sendBuf = UDS_GetIsotpLinkSendBuf(&g_Can2PtoC2Link);
		recvBuf = UDS_GetIsotpLinkRecvBuf(&g_Can2PtoC2Link);
		isotp_init_link(&g_Can2PtoC2Link, PARENT_CHILD2_ID,
						sendBuf, UDS_GetIsotpLinkSendBufSize(&g_Can2PtoC2Link),
						recvBuf, UDS_GetIsotpLinkRecvBufSize(&g_Can2PtoC2Link));
		UDS_ReturnIsotpLinkSendBuf(&g_Can2PtoC2Link);
		UDS_ReturnIsotpLinkRecvBuf(&g_Can2PtoC2Link);
}

	if (myRole == ECP_CHILD_1) {
		// Can2 parent to child1 link
		sendBuf = UDS_GetIsotpLinkSendBuf(&g_Can2PtoC1Link);
		recvBuf = UDS_GetIsotpLinkRecvBuf(&g_Can2PtoC1Link);
		isotp_init_link(&g_Can2PtoC1Link, CHILD1_PARENT_ID,
						sendBuf, UDS_GetIsotpLinkSendBufSize(&g_Can2PtoC1Link),
						recvBuf, UDS_GetIsotpLinkRecvBufSize(&g_Can2PtoC1Link));
		UDS_ReturnIsotpLinkSendBuf(&g_Can2PtoC1Link);
		UDS_ReturnIsotpLinkRecvBuf(&g_Can2PtoC1Link);
	}

	if (myRole == ECP_CHILD_2) {
		// Can2 parent to child2 link
		sendBuf = UDS_GetIsotpLinkSendBuf(&g_Can2PtoC2Link);
		recvBuf = UDS_GetIsotpLinkRecvBuf(&g_Can2PtoC2Link);
		isotp_init_link(&g_Can2PtoC2Link, CHILD2_PARENT_ID,
						sendBuf, UDS_GetIsotpLinkSendBufSize(&g_Can2PtoC2Link),
						recvBuf, UDS_GetIsotpLinkRecvBufSize(&g_Can2PtoC2Link));
		UDS_ReturnIsotpLinkSendBuf(&g_Can2PtoC2Link);
		UDS_ReturnIsotpLinkRecvBuf(&g_Can2PtoC2Link);
	}


    /*
     * ms timer for ISO-TP
     */

	/* Create the one shot timer, storing the handle to the created timer in xOneShotTimer. */
	mstimer = xTimerCreate(
		/* Text name for the software timer - not used by FreeRTOS. */
		"mstimer",
		/* The software timer's period in ticks. */
		mainmMtimerPeriod,
		/* Setting uxAutoRealod to pdTRUE creates a continuous software timer. */
		pdTRUE,
		/* This example does not use the timer id. */
		0,
		/* The callback function to be used by the software timer being created. */
		prvMsTimerCallback );
	xTimerStart(mstimer,0);

}



/* functions declared in isopt_user.h and used by isopt stack to access CAN bus */

/* required, this must send a single CAN message with the given arbitration
 * ID (i.e. the CAN message ID) and data. The size will never be more than 8
 * bytes. */
int  isotp_user_send_can(const uint32_t arbitration_id,
						 const uint8_t* data, const uint8_t size)
{

	/* Choose the CAN bus based on Arbitration ID */
	if ((arbitration_id == FunCanID) || ( arbitration_id == PhyCanRspID)) {
		return SendUdsMessageCAN1(arbitration_id, data, size);
	} else {
		return CAN2_SendUdsMessage(arbitration_id, data, size);
	}
}

/* required, return system tick, unit is millisecond */
uint32_t isotp_user_get_ms(void) {
	//TODO: This only works because we are running at 1kHz for context switches
	// in the future it would be good to make this a Periodic interrupt (NXP)
	return  xTaskGetTickCount();
}

/* optional, provide to receive debugging log messages */
void isotp_user_debug(const char* message, ...) {
	// ...
}


// Buffer access functions
/* Buffer access function for send buffer size
*
 * Function: UDS_GetIsotpLinkSendBufSize
 * Input: 	pointer to link
 * Return: 	size of requested buffer
 * Notes:
 */
int UDS_GetIsotpLinkSendBufSize(IsoTpLink * link)
{
	int size  = 0;
	if (link == &g_phylink) {
		size = sizeof(isotpPhySendBuf);
	} else if (link == &g_funclink) {
		size = sizeof(isotpFuncSendBuf);
	} else if (( link == &g_Can2PtoC1Link)|| ( link == &g_Can2PtoC2Link)) {
		if (getECPRole() == ECP_PARENT) {
			size = sizeof(isotpCan2LargeBuf);
		} else {
			size = sizeof(isotpCan2SmallBuf1);
		}

	}
	return size;
}

/* Buffer access function for send buffer
*
 * Function: UDS_GetIsotpLinkSendBuf
 * Input: 	pointer to link
 * Return: 	pointer to requested buffer
 * Notes: 	If buffer access need to be serialized this function will wait for the appropriate semaphore
 *          Always call UDS_GetIsotpLinkSendBuf() to return buffer after use
 */
uint8_t * UDS_GetIsotpLinkSendBuf(IsoTpLink * link)
{
	uint8_t * buf = NULL;
	if (link == &g_phylink) {
		// use semaphore to serialize access to buffer and hence sending messages
		// helps make messages thread safe
		if(xIsotpPhySendBufSemaphore != NULL) xSemaphoreTake(xIsotpPhySendBufSemaphore,portMAX_DELAY);
		buf = isotpPhySendBuf;
	} else if (link == &g_funclink) {
		buf = isotpFuncSendBuf;
	} else if ( (link == &g_Can2PtoC1Link) || (link == &g_Can2PtoC2Link)) {
		// If parent the send buffer is large while for child it is small
		if (getECPRole() == ECP_PARENT) {
			buf = isotpCan2LargeBuf;
		} else {
			buf = isotpCan2SmallBuf1;
		}
	}

	return buf;
}

/* Buffer access function to return send buffer
*
 * Function: UDS_ReturnIsotpLinkSendBuf
 * Input: 	pointer to link
 * Return: 	none
 * Notes: 	If buffer access need to be serialized this function will indicate that the buffer is free
 *          Always call this function after UDS_GetIsotpLinkSendBuf() to return buffer after use
 */
void UDS_ReturnIsotpLinkSendBuf(IsoTpLink * link)
{
	/* only need to do something for link buffers that need to be serialized */
	if (link == &g_phylink) {
		if(xIsotpPhySendBufSemaphore != NULL) xSemaphoreGive(xIsotpPhySendBufSemaphore);
	}
}

/* Buffer access function for Receive buffer size
*
 * Function: UDS_GetIsotpLinkRecvBufSize
 * Input: 	pointer to link
 * Return: 	size of requested buffer
 * Notes:
 */
int UDS_GetIsotpLinkRecvBufSize(IsoTpLink * link)
{
	int size  = 0;
	if (link == &g_phylink) {
		size = sizeof(isotpPhyRecvBuf);
	} else if (link == &g_funclink) {
		size = sizeof(isotpFuncRecvBuf);
	} else if (link == &g_Can2PtoC1Link) {
		// If parent the receive buffer is small while for child it is large
		if (getECPRole() == ECP_PARENT) {
			size = sizeof(isotpCan2SmallBuf1);
		} else {
			size = sizeof(isotpCan2LargeBuf);
		}
	} else if (link == &g_Can2PtoC2Link) {
		// If parent the receive buffer is small while for child it is large
		if (getECPRole() == ECP_PARENT) {
			size = sizeof(isotpCan2SmallBuf2);
		} else {
			size = sizeof(isotpCan2LargeBuf);
		}
	}
	return size;
}

/* Buffer access function for Receive buffer
*
 * Function: UDS_GetIsotpLinkRecvBuf
 * Input: 	pointer to link
 * Return: 	pointer to requested buffer
 * Notes: 	If buffer access need to be serialized this function will wait for the appropriate semaphore
 *          Always call UDS_ReturnIsotpLinkRecvBuf() to return buffer after use
 */
uint8_t * UDS_GetIsotpLinkRecvBuf(IsoTpLink * link)
{
	uint8_t * buf = NULL;
	if (link == &g_phylink) {
		buf = isotpPhyRecvBuf;
	} else if (link == &g_funclink) {
		buf = isotpFuncRecvBuf;
	} else if (link == &g_Can2PtoC1Link) {
		// If parent the receive buffer is small while for child it is large
		if (getECPRole() == ECP_PARENT) {
			buf = isotpCan2SmallBuf1;
		} else {
			buf = isotpCan2LargeBuf;
		}
	} else if (link == &g_Can2PtoC2Link) {
		// If parent the receive buffer is small while for child it is large
		if (getECPRole() == ECP_PARENT) {
			buf = isotpCan2SmallBuf2;
		} else {
			buf = isotpCan2LargeBuf;
		}
	}

	return buf;
}

/* Buffer access function to return receive buffer
*
 * Function: UDS_ReturnIsotpLinkRecvBuf
 * Input: 	pointer to link
 * Return: 	none
 * Notes: 	If buffer access need to be serialized this function will indicate that the buffer is free
 *          Always call this function after UDS_GetIsotpLinkRecvBuf() to return buffer after use
 */
void UDS_ReturnIsotpLinkRecvBuf(IsoTpLink * link)
{
	/* only need to do something for link buffers that need to be serialized */
}

// End Buffer access functions


