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
#include "IMI_NM.h"


/*--Defines--*/
#define SNA  0xFF

/* Function declarations */


/*--Global Variables--*/


int			ret, NMrxCount,NMtxCount;
uint8_t 	DestinationID;

/* Allocate send and receive buffer statically in RAM */

/* currently functional addressing is not supported with multi-frame messages */

/*--Prototypes--*/


/*--CODE--*/
void IMI_NM_Init()
{
	NMrxCount = 0;
	NMtxCount = 0;

}


void IMI_NM_can( uint8_t* message)

{
	canMessageType messageStruct;
	uint8_t bitFieldValue;
	opcodept21 OpCodePt2;
	memcpy (&messageStruct.data,message,8);

	//A keep bust awake while we are awake message
	if (messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Mode == Ring
			&& messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Sleep_Ack == false
			&& sleep_flag == AWAKE
			&& messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Sleep_Ind == false)
	{
		OpCodePt2.NmOpCode2u.NM_Ud_Launch=0;
		OpCodePt2.NmOpCode2u.NM_Sleep_Ack=messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Sleep_Ack;
		OpCodePt2.NmOpCode2u.NM_Sleep_Ind=messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Sleep_Ind;
		SendNmMessage(Ring,DestinationID,OpCodePt2.NmOpCode2);
	}
	//request to go to sleep
	if (messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Mode == Ring
			&& messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Sleep_Ack == false
			//&& sleep_flag == AWAKE
			&& messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Sleep_Ind == true)
	{
		OpCodePt2.NmOpCode2u.NM_Ud_Launch=0;
		OpCodePt2.NmOpCode2u.NM_Sleep_Ack=messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Sleep_Ack;
		OpCodePt2.NmOpCode2u.NM_Sleep_Ind=messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Sleep_Ind;
		SendNmMessage(Ring,DestinationID,OpCodePt2.NmOpCode2);
	}
	//now Go to sleep
	if (messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Mode == Ring
			&& messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Sleep_Ack == true
			//&& sleep_flag == AWAKE
			&& messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Sleep_Ind == true)
	{
		OpCodePt2.NmOpCode2u.NM_Ud_Launch=0;
		OpCodePt2.NmOpCode2u.NM_Sleep_Ack=messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Sleep_Ack;
		OpCodePt2.NmOpCode2u.NM_Sleep_Ind=messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Sleep_Ind;
//		SendNmMessage(Ring,OpCodePt2.NmOpCode2);
		sleep_flag=GO_TO_SLEEP;
		// start the sleep delay timer
		xTimerStart(xOneShotTimer2,0);
	}
	//Wake up message if we are not already awake
	if (messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Mode == Ring
			&& messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Sleep_Ack == false
			&& messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Sleep_Ind == false
			//&& ( sleep_flag == SLEEPING || sleep_flag == WAKEING)
			&& !(sleep_flag == AWAKE)
			)
	{
	// its a wake-up command. resume all scheduler tasks and set the sleep flag to awake
		taskENTER_CRITICAL();
		vTaskResume(can1_send);
		vTaskResume(convert_acd);
		vTaskResume(valve_tran);
		vTaskResume(valve_state);
		vTaskResume(ECP_UDS1);
		sleep_flag=AWAKE;
		xTimerStop(xOneShotTimer,0);
		xTimerStop(xOneShotTimer2,0);
		taskEXIT_CRITICAL();
	// send ring message
		OpCodePt2.NmOpCode2u.NM_Ud_Launch=0;
		OpCodePt2.NmOpCode2u.NM_Sleep_Ack=messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Sleep_Ack;
		OpCodePt2.NmOpCode2u.NM_Sleep_Ind=messageStruct.data.data0_32bits.nm_appl_nmt.values.NM_Sleep_Ind;
		SendNmMessage(Ring,DestinationID,OpCodePt2.NmOpCode2);
	}
}

