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

/* mSec timer for isotp */
#define mainmMtimerPeriod pdMS_TO_TICKS( 1 )
static uint32_t msTimer_time;

void prvMsTimerCallback( TimerHandle_t mstimer )
{
	msTimer_time++;
}


/*
 *
 */

void	isotpInit() {

	// Initialize the isotp links

	// Physical link
	uint8_t *sendBuf = UDS_GetIsotpLinkSendBuf(&g_phylink);
	uint8_t *recvBuf = UDS_GetIsotpLinkRecvBuf(&g_phylink);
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
    // Can2 Braodcast link
    sendBuf = UDS_GetIsotpLinkSendBuf(&g_C2BcastLink);
	recvBuf = UDS_GetIsotpLinkRecvBuf(&g_C2BcastLink);
    isotp_init_link(&g_C2BcastLink, PARENT_CHILD1_ID,
    				sendBuf, UDS_GetIsotpLinkSendBufSize(&g_C2BcastLink),
					recvBuf, UDS_GetIsotpLinkRecvBufSize(&g_C2BcastLink));
    UDS_ReturnIsotpLinkSendBuf(&g_C2BcastLink);
    UDS_ReturnIsotpLinkRecvBuf(&g_C2BcastLink);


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
		return SendUdsMessageCAN2(arbitration_id, data, size);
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

