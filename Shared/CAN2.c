/*
 * CAN2.c
 *
 * Author: R. Bailey
 * 8/8/19
 *

 */

#include "string.h"
#include "FreeRTOS.h"
#include "flexcan_driver.h"
#include "flexcan_hw_access.h"
#include "CAN2.h"
#include "ECP_MASTER_DEFS.h"
#include "canCom2.h"
#include "pins_driver.h"
#include "CANMapping.h"
#include "ConfigSettings.h"
#include "Valves.h"
#include "pwrMan1.h"
#include "timers.h"
#include "flash_driver.h"
#include "isotp_user.h"
#include "isotp.h"
#include "IMI_NM.h"
#include "ECP_UDS.h"
#include "utilities.h"
#include "isotp_link.h"
#include "UDS_DTC.h"
#include "SEGGER_SYSVIEW.h"


#ifndef FLASHLOADER
#include "OsWatchDog.h"
#endif

/*--Defines--*/


#define STATUS1_TX_MB 12	/*Status 1  Message Buffer*/
#define STATUS2_TX_MB 13 /*Status 2 Message Buffer*/
#define STATUS3_TX_MB 14 /*Status 2 Message Buffer*/
#define STATUS4_TX_MB 15 /*Status 2 Message Buffer*/

#define STATUS1_RX_MB 0	/*Status 1  Message Buffer*/

#define SEND_RETRY_COUNTER2	200

#define DTCCAN2Timer_PERIOD pdMS_TO_TICKS( 2000 )

/*
 * flash variables declared here
 */

/* Write your local variable definition here */
status_t ret;        /* Store the driver APIs return code */
//    uint32_t address;
//    uint32_t size;
uint32_t failAddr;
uint32_t g_i;
TickType_t	temp1;

void checkForValve_Child1(uint8_t, controlTypeNames );
void checkForValve_Child2(uint8_t, controlTypeNames );
status_t sendCan2Message(uint8_t instance, uint8_t mailBoxId, const flexcan_data_info_t *txInfo, uint32_t canMsgId, const uint8_t *messageData);

/* Data source for program operation */
#define BUFFER_SIZE         0x100u          /* Size of data source */
uint8_t sourceBuffer[BUFFER_SIZE];


/*--Global Variables--*/

flexcan_data_info_t CstatData1, CstatData2, CstatData3, CstatData4;
uint8_t payload1[8], payload2[8], payload3[8];


/*
 * Global variables - task handles
 */


/*--CODE--*/

/*
 * timer service routine for ECP children communication
 */
static void DTCCAN2TimerTimerCallback( TimerHandle_t xTimer )
{
	if (Child1Installed == true)
	{
		if (Child1CAN2ComCounter == 0)
		{
			ECP2ComFaultStatus(1);
		}
		else
		{
			ECP2ComFaultStatus(0);
		}
	}

	Child1CAN2ComCounter =0;

	// now for child 2

	if (Child2Installed == true)
	{
		if (Child2CAN2ComCounter == 0)
		{
			ECP3ComFaultStatus(1);
		}
		else
		{
			ECP3ComFaultStatus(0);
		}
	}

	Child2CAN2ComCounter =0;

}

/*
 *Function: CAN2_Init
 * Input: 	none
 * Return: 	AppStatus - did function succeed?
 * Notes: 	Setup CAN2 to operate on IMI CAN
 */

AppStatusTypeDef CAN2_Init(void)
{
	AppStatusTypeDef AppStatus = APP_OK;
	status_t MCALstatus;


	CstatData1.data_length = 8;
	CstatData1.enable_brs = false;
	CstatData1.fd_enable = false;
	CstatData1.fd_padding = 0;
	CstatData1.is_remote = false;
	CstatData1.msg_id_type = FLEXCAN_MSG_ID_EXT;

	CstatData2.data_length = 8;
	CstatData2.enable_brs = false;
	CstatData2.fd_enable = false;
	CstatData2.fd_padding = 0;
	CstatData2.is_remote = false;
	CstatData2.msg_id_type = FLEXCAN_MSG_ID_EXT;

	CstatData3.data_length = 8;
	CstatData3.enable_brs = false;
	CstatData3.fd_enable = false;
	CstatData3.fd_padding = 0;
	CstatData3.is_remote = false;
	CstatData3.msg_id_type = FLEXCAN_MSG_ID_EXT;

	CstatData4.data_length = 8;
	CstatData4.enable_brs = false;
	CstatData4.fd_enable = false;
	CstatData4.fd_padding = 0;
	CstatData4.is_remote = false;
	CstatData4.msg_id_type = FLEXCAN_MSG_ID_EXT;


	MCALstatus = FLEXCAN_DRV_ConfigTxMb(CAN_INST_2, STATUS1_TX_MB, &CstatData1, IMI_ID_04);
	MCALstatus = FLEXCAN_DRV_ConfigTxMb(CAN_INST_2, STATUS2_TX_MB, &CstatData2, IMI_ID_05);
	MCALstatus = FLEXCAN_DRV_ConfigTxMb(CAN_INST_2, STATUS3_TX_MB, &CstatData3, PARENT_CHILD1_ID);
	MCALstatus = FLEXCAN_DRV_ConfigTxMb(CAN_INST_2, STATUS4_TX_MB, &CstatData4, PARENT_CHILD2_ID);

	/*init using NXP libraries*/
	MCALstatus = FLEXCAN_DRV_Init(CAN_INST_2, &canCom2_State, &canCom2_InitConfig0);
	/* Create the one shot timer, storing the handle to the created timer in xOneShotTimer. */
	DTCCAN2Timer = xTimerCreate(
			/* Text name for the software timer - not used by FreeRTOS. */
			"2Second",
			/* The software timer's period in ticks. */
			DTCCAN2Timer_PERIOD,
			/* Setting uxAutoRealod to pdFALSE creates a one-shot software timer. */
			pdTRUE,
			/* This example does not use the timer id. */
			0,
			/* The callback function to be used by the software timer being created. */
			DTCCAN2TimerTimerCallback );

	if(STATUS_SUCCESS != MCALstatus)
	{
		AppStatus = APP_ERROR;
	}
	CAN2_Rec_Init();

	return AppStatus;
}

/*
 * Function: CAN2_Rec_Init
 * Input: 	none
 * Return: 	none
 * Notes: 	Setup FIFO receive ID's to operate on DTNA Exterior CAN
 */
void CAN2_Rec_Init(void)
{
	// set ID table elements, specifies an IDs to be used as acceptance criteria for the FIFO
	const flexcan_id_table_t IDTable2[24] = {
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = IMI_ID_00
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = IMI_ID_01
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = IMI_ID_04
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = IMI_ID_05
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = CHILD1_PARENT_ID
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = CHILD2_PARENT_ID
			},

			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = PARENT_CHILD1_ID
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = PARENT_CHILD2_ID
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = IMI_ID_10
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = IMI_ID_11
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = IMI_ID_14
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = IMI_ID_15
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = IMI_ID_20
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = IMI_ID_21
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = NM_APPL_NWT_ID
			}


	};


	FLEXCAN_DRV_ConfigRxFifo(CAN_INST_2, FLEXCAN_RX_FIFO_ID_FORMAT_A, IDTable2);
	//We would like to use a mask for ALL NM messages, but need to know the range
	//And how the masking works on this chip before we use it...
	//FLEXCAN_DRV_SetRxIndividualMask(CAN_INST_1,FLEXCAN_MSG_ID_EXT , );





	Child1CAN2ComCounter = 0;
	Child2CAN2ComCounter = 0;

	xTimerStart(DTCCAN2Timer,0);
}

/*
 * Task: CAN2_RecieveMessage
 * Input: 	vTaskCreate argument
 * Return: 	none
 * Notes: 	task for periodically checking for a received message and
 *			sending it forward on the task queue
 */
void CAN2_RecieveMessage(void * parameters)
{

	canMessageType messageStruct;
	flexcan_msgbuff_t recievedData;
	flexcan_msgbuff_t localCanData;

	/***************************************************
	 *			Start CODE
	 *
	 *			Initialize the CAN 1 interface for FIFO receive operation
	 *
	 **************************************************/
//#ifndef FLASHLOADER
	static const flexcan_msgbuff_t emptyData = {0};
	recievedData = emptyData;
	localCanData = emptyData;
//#endif

	/* Start receive data after a Rx FIFO interrupt occurs */
	FLEXCAN_DRV_RxFifo(CAN_INST_2, &recievedData);


	for( ;; )
	{


		WhoAmI = utillities_GetEcpBankId();



		/* Wait until the previous FlexCAN receive is completed */
		if(FLEXCAN_DRV_GetTransferStatus(CAN_INST_2, STATUS1_RX_MB) == STATUS_SUCCESS)
		{



			// copy data from CAN message to message structure for processing by the following code
			messageStruct.messageID = recievedData.msgId;
			// TODO: FIx length from hard define of 8
			memcpy (&messageStruct.data,&recievedData.data,8);
			memcpy (&localCanData, &recievedData, sizeof(recievedData));
//#ifndef FLASHLOADER
			recievedData = emptyData;
//#endif

			/* Start receive data after a Rx FIFO interrupt occurs */
			FLEXCAN_DRV_RxFifo(CAN_INST_2, &recievedData);

			if(messageStruct.messageID == PARENT_CHILD1_ID)
			{
				if (WhoAmI == child1 ) {
					isotp_on_can_message_ts(&g_Can2PtoC1Link, (uint8_t*)&messageStruct.data, 8);
				}
			}
			if(messageStruct.messageID == PARENT_CHILD2_ID)
			{
				if (WhoAmI == child2 ) {
					isotp_on_can_message_ts(&g_Can2PtoC2Link, (uint8_t*)&messageStruct.data, 8);
				}
			}
			else if(messageStruct.messageID == CHILD1_PARENT_ID)
			{

				if (WhoAmI == main_ecp) {
					SEGGER_SYSVIEW_PrintfHost("c%X", localCanData.data[1]);
					isotp_on_can_message_ts(&g_Can2PtoC1Link, (uint8_t*)&messageStruct.data, 8);
					Child1CAN2ComCounter++;
				}
			}
			else if(messageStruct.messageID == CHILD2_PARENT_ID)
			{
				if (WhoAmI == main_ecp) {
					SEGGER_SYSVIEW_PrintfHost("C%X", localCanData.data[1]);
					isotp_on_can_message_ts(&g_Can2PtoC2Link, (uint8_t*)&messageStruct.data, 8);
					Child2CAN2ComCounter++;
				}
			}
			else if(messageStruct.messageID == IMI_ID_04 && WhoAmI == child1 )	//child 1
			{
				checkForValve_Child1(localCanData.data[0], localCanData.data[1]);
			}
			else if(messageStruct.messageID == IMI_ID_05 && WhoAmI == child2)	//child 2
			{
				checkForValve_Child2(localCanData.data[0], localCanData.data[1]);
			}
			else if(messageStruct.messageID == IMI_ID_00)
			{
				valveCurrentStates[localCanData.data[0]+6].valveState = localCanData.data[1];
			}
			else if(messageStruct.messageID == IMI_ID_01)
			{
				valveCurrentStates[localCanData.data[0]+12].valveState = localCanData.data[1];
			}
			else if(messageStruct.messageID == IMI_ID_10 && WhoAmI == main_ecp)
			{
				valveTestStatus(localCanData.data[0], localCanData.data[1]+6);
				Child1CAN2ComCounter++;
			}
			else if(messageStruct.messageID == IMI_ID_11 && WhoAmI == main_ecp)
			{
				valveTestStatus(localCanData.data[0], localCanData.data[1]+12);
				Child2CAN2ComCounter++;
			}
			else if(messageStruct.messageID == IMI_ID_20 && WhoAmI == main_ecp)
			{
				boardTestStatusChild(child1, localCanData.data[0]);
				Child1CAN2ComCounter++;
			}
			else if(messageStruct.messageID == IMI_ID_21 && WhoAmI == main_ecp)
			{
				boardTestStatusChild(child2, localCanData.data[0]);
				Child2CAN2ComCounter++;
			}
			else if(WhoAmI != main_ecp && ((messageStruct.messageID & 0xffffff00) == 0x18ff8000) )
			{
#ifndef FLASHLOADER
				IMI_NM_can((canMessageType*)&messageStruct);
#endif
			}
		}
		//A value of zero allows another task to run, but will come back to this one the others are done.
		vTaskDelay(0);
#ifndef FLASHLOADER
		can2RecWatchCount=0;
#endif

	}

}
/*send child 1 message*/
void CAN2_SendChild1Message(uint8_t ValveID , uint8_t ValveDirection)
{
	uint8_t	payloadChild[8];

	payloadChild[0] = ValveID;
	payloadChild[1] = ValveDirection;

	sendCan2Message(CAN_INST_2,STATUS1_TX_MB,&CstatData1,IMI_ID_04,payloadChild);

}
/*send child 1 DTC message*/
void CAN2_SendChild1DTCMessage(bool pass, uint8_t valve)
{
	uint8_t	payloadChild[8];

	payloadChild[0] = pass;
	payloadChild[1] = valve;

	sendCan2Message(CAN_INST_2,STATUS1_TX_MB,&CstatData1,IMI_ID_14,payloadChild);

}
/*send child 2 message*/
void CAN2_SendChild2Message(uint8_t ValveID , uint8_t ValveDirection)
{
	uint8_t	payloadChild[8];

	payloadChild[0] = ValveID;
	payloadChild[1] = ValveDirection;

	sendCan2Message(CAN_INST_2,STATUS1_TX_MB,&CstatData1,IMI_ID_05,payloadChild);

}
/*send child 2 DTC message*/
void CAN2_SendChild2DTCMessage(bool pass, uint8_t valve)
{
	uint8_t	payloadChild[8];

	payloadChild[0] = pass;
	payloadChild[1] = valve;

	sendCan2Message(CAN_INST_2,STATUS1_TX_MB,&CstatData1,IMI_ID_15,payloadChild);

}
/*send child 1 to parent message*/
void CAN2_SendParentFromChild1Message(uint8_t ValveID , uint8_t ValveState)
{
	uint8_t	payloadChild[8];

	payloadChild[0] = ValveID;
	payloadChild[1] = ValveState;

	sendCan2Message(CAN_INST_2,STATUS1_TX_MB,&CstatData1,IMI_ID_00,payloadChild);

}
/*send child 1 to parent DTC message*/
void CAN2_SendParentFromChild1DTCMessage(bool pass, uint8_t valve)
{
	uint8_t	payloadChild[8];

	payloadChild[0] = pass;
	payloadChild[1] = valve;

	sendCan2Message(CAN_INST_2,STATUS1_TX_MB,&CstatData1,IMI_ID_10,payloadChild);

}

/*send child 1 to parent DTC message*/
void CAN2_SendParentFromChild1DTC1Message(bool pass)
{
	uint8_t	payloadChild[8];

	payloadChild[0] = pass;

	sendCan2Message(CAN_INST_2,STATUS1_TX_MB,&CstatData1,IMI_ID_20,payloadChild);

}
/*send child 2 to parent message*/
void CAN2_SendParentFromChild2Message(uint8_t ValveID , uint8_t ValveState)
{
	uint8_t	payloadChild[8];

	payloadChild[0] = ValveID;
	payloadChild[1] = ValveState;

	sendCan2Message(CAN_INST_2,STATUS1_TX_MB,&CstatData1,IMI_ID_01,payloadChild);

}
/*send child 2 to parent DTC message*/
void CAN2_SendParentFromChild2DTCMessage(bool pass, uint8_t valve)
{
	uint8_t	payloadChild[8];

	payloadChild[0] = pass;
	payloadChild[1] = valve;

	sendCan2Message(CAN_INST_2,STATUS1_TX_MB,&CstatData1,IMI_ID_11,payloadChild);

}
/*send child 2 to parent DTC message*/
void CAN2_SendParentFromChild2DTC1Message(bool pass)
{
	uint8_t	payloadChild[8];

	payloadChild[0] = pass;

	sendCan2Message(CAN_INST_2,STATUS1_TX_MB,&CstatData1,IMI_ID_21,payloadChild);

}
//Send NM Message from Parent to the chileren, only ment for wake and sleep....
void CAN2_SendChildNmMessage(bool goToSleep)
{
	uint8_t payloadChild[8];


	if(WhoAmI == main_ecp)
	{
		payloadChild[0]= 0xFD ;
		payloadChild[1]= 0xDA ;
		if(goToSleep == true)
		{
			payloadChild[2]= 0xC4 ;
		}
		else
		{
			payloadChild[2]= 0x04 ;
		}
		payloadChild[3]= 0x0F ;
		payloadChild[4]= 0x30 ;
		payloadChild[5]= 0x00 ;
		payloadChild[6]= 0xFF ;
		payloadChild[7]= 0x04 ;

		sendCan2Message(CAN_INST_2,STATUS2_TX_MB,&CstatData2,NM_APPL_NWT_ID,payloadChild);



	}
}

/*
 * Task: CAN2_SendStatus
 * Input: 	vTaskCreate argument
 * Return: 	none
 * Notes: 	task for periodically sending the status of the ECP
 */
void CAN2_SendStatus(void * argument)
{

}


int CAN2_SendUdsMessage(const uint32_t arbitration_id,
		const uint8_t* data, const uint8_t size)
{
//	status_t result= STATUS_BUSY;
	uint8_t send_mb_idx = STATUS3_TX_MB;  // child 1 MB
//	uint16_t i =0;
	flexcan_data_info_t * send_mb_status = &CstatData3;
	int ret_val = ISOTP_RET_OK;

	if ((arbitration_id == CHILD2_PARENT_ID) ||(arbitration_id == PARENT_CHILD2_ID)) {
		send_mb_idx = STATUS4_TX_MB; // child 2 MB
		send_mb_status = &CstatData4;
	}


	//result =
			sendCan2Message(
			CAN_INST_2,
			send_mb_idx,
			send_mb_status,
			arbitration_id,
			data);



	return ret_val;
}

status_t sendCan2Message(uint8_t instance, uint8_t mailBoxId, const flexcan_data_info_t *txInfo, uint32_t canMsgId, const uint8_t *messageData)
{
	uint16_t retryCount = 0;
	status_t result= STATUS_BUSY;

	while((result == STATUS_BUSY) && (retryCount < SEND_RETRY_COUNTER2))
	{
		result =FLEXCAN_DRV_Send(instance,mailBoxId,txInfo,canMsgId,messageData);
		retryCount++;
	}
	if(retryCount >= SEND_RETRY_COUNTER2)
	{

		FLEXCAN_SetMsgBuffIntCmd(CAN1, mailBoxId, true);
	}
	return result;
}
