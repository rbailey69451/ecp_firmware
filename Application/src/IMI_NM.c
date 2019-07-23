/*
 * IMI_NM.c
 *
 *  Created on: Jul 17, 2019
 *      Author: RBailey
 */

/*--Includes--*/

#include "string.h"
#include "FreeRTOS.h"
#include "flexcan_driver.h"
#include "CAN1.h"
#include "ECP_MASTER_DEFS.h"
#include "canCom1.h"
#include "pins_driver.h"
#include "CANMapping.h"
#include "Valves.h"
#include "pwrMan1.h"
#include "timers.h"
#include "flash_driver.h"
#include "isotp_user.h"
#include "isotp.h"
#include "ECP_UDS.h"

/*--Defines--*/


/* Function declarations */


/*--Global Variables--*/


int	ret;


/* Allocate send and receive buffer statically in RAM */

/* currently functional addressing is not supported with multi-frame messages */

/*--Prototypes--*/


/*--CODE--*/

uint8_t bitFieldValue;

	bitFieldValue = messageStruct.data.data0_32bits.sca_c2.values.IgnSw_Stat_SCA;
	if (bitFieldValue == 0 && sleep_flag == AWAKE)
	{
		sleep_flag=GO_TO_SLEEP;
		// start the sleep delay timer
		xTimerStart(xOneShotTimer2,0);
	}
	if (bitFieldValue == 1 && ( sleep_flag == SLEEPING || sleep_flag == WAKEING))
	{
	// its a wake-up command. resume all scheduler tasks and set the sleep flag to awake
		taskENTER_CRITICAL();
		vTaskResume(can1_send);
		vTaskResume(convert_acd);
		vTaskResume(valve_tran);
		vTaskResume(valve_state);
		sleep_flag=AWAKE;
		xTimerStop(xOneShotTimer,0);
		taskEXIT_CRITICAL();
	}


