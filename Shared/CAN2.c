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

/*--Defines--*/


#define STATUS1_TX_MB 12	/*Status 1  Message Buffer*/
#define STATUS2_TX_MB 13 /*Status 2 Message Buffer*/
#define STATUS3_TX_MB 14 /*Status 2 Message Buffer*/
#define STATUS4_TX_MB 15 /*Status 2 Message Buffer*/
#define STATUS1_RX_MB 0	/*Status 1  Message Buffer*/

/*
 * flash variables declared here
 */
  /* Write your local variable definition here */
    status_t ret;        /* Store the driver APIs return code */
//    uint32_t address;
//    uint32_t size;
    uint32_t failAddr;
    uint32_t i,j;
    TickType_t	temp1;


/* Data source for program operation */
#define BUFFER_SIZE         0x100u          /* Size of data source */
uint8_t sourceBuffer[BUFFER_SIZE];


/*--Global Variables--*/

flexcan_data_info_t statData1, statData2, statData3, statData4;
uint8_t payload1[8], payload2[8], payload3[8];


/*
 * Global variables - task handles
 */



const flexcan_user_config_t canCom2_Config_freez = {
    .fd_enable = false,
    .pe_clock = FLEXCAN_CLK_SOURCE_OSC,
    .max_num_mb = 16,
    .num_id_filters = FLEXCAN_RX_FIFO_ID_FILTERS_8,
    .is_rx_fifo_needed = true,
    .flexcanMode = FLEXCAN_FREEZE_MODE,
    .payload = FLEXCAN_PAYLOAD_SIZE_8,
    .bitrate = {
        .propSeg = 7,
        .phaseSeg1 = 4,
        .phaseSeg2 = 1,
        .preDivider = 0, //this preDiv is designed to get PEclock/(preDivider+1)=8mhz
        .rJumpwidth = 1
    },
    .bitrate_cbt = {
        .propSeg = 7,
        .phaseSeg1 = 4,
        .phaseSeg2 = 1,
        .preDivider = 0,
        .rJumpwidth = 1
    },
    .transfer_type = FLEXCAN_RXFIFO_USING_INTERRUPTS,
    .rxFifoDMAChannel = 0U
};

const flexcan_user_config_t canCom2_Config_disable = {
    .fd_enable = false,
    .pe_clock = FLEXCAN_CLK_SOURCE_OSC,
    .max_num_mb = 16,
    .num_id_filters = FLEXCAN_RX_FIFO_ID_FILTERS_24,
    .is_rx_fifo_needed = true,
    .flexcanMode = FLEXCAN_DISABLE_MODE,
    .payload = FLEXCAN_PAYLOAD_SIZE_8,
    .bitrate = {
        .propSeg = 7,
        .phaseSeg1 = 4,
        .phaseSeg2 = 1,
        .preDivider = 0, //this preDiv is designed to get PEclock/(preDivider+1)=8mhz
        .rJumpwidth = 1
    },
    .bitrate_cbt = {
        .propSeg = 7,
        .phaseSeg1 = 4,
        .phaseSeg2 = 1,
        .preDivider = 0,
        .rJumpwidth = 1
    },
    .transfer_type = FLEXCAN_RXFIFO_USING_INTERRUPTS,
    .rxFifoDMAChannel = 0U
};


/*--CODE--*/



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

    statData1.data_length = 8;
    statData1.enable_brs = false;
    statData1.fd_enable = false;
    statData1.fd_padding = 0;
    statData1.is_remote = false;
    statData1.msg_id_type = FLEXCAN_MSG_ID_EXT;

    statData2.data_length = 8;
    statData2.enable_brs = false;
    statData2.fd_enable = false;
    statData2.fd_padding = 0;
    statData2.is_remote = false;
    statData2.msg_id_type = FLEXCAN_MSG_ID_EXT;

    statData3.data_length = 8;
    statData3.enable_brs = false;
    statData3.fd_enable = false;
    statData3.fd_padding = 0;
    statData3.is_remote = false;
    statData3.msg_id_type = FLEXCAN_MSG_ID_EXT;

    statData4.data_length = 8;
    statData4.enable_brs = false;
    statData4.fd_enable = false;
    statData4.fd_padding = 0;
    statData4.is_remote = false;
    statData4.msg_id_type = FLEXCAN_MSG_ID_EXT;

    MCALstatus = FLEXCAN_DRV_ConfigTxMb(CAN_INST_2, STATUS1_TX_MB, &statData1, IMI_ID_04);
    MCALstatus = FLEXCAN_DRV_ConfigTxMb(CAN_INST_2, STATUS2_TX_MB, &statData2, IMI_ID_05);
    MCALstatus = FLEXCAN_DRV_ConfigTxMb(CAN_INST_2, STATUS3_TX_MB, &statData3, CHILD1_PARENT_ID);
    MCALstatus = FLEXCAN_DRV_ConfigTxMb(CAN_INST_2, STATUS4_TX_MB, &statData4, CHILD2_PARENT_ID);

	/*init using NXP libraries*/
	MCALstatus = FLEXCAN_DRV_Init(CAN_INST_2, &canCom2_State, &canCom2_InitConfig0);


	if(STATUS_SUCCESS != MCALstatus)
	{
		AppStatus = APP_ERROR;
	}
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
	const flexcan_id_table_t IDTable2[] = {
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
					.id = IMI_ID_02
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = IMI_ID_03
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
			}

	};


	FLEXCAN_DRV_ConfigRxFifo(CAN_INST_2, FLEXCAN_RX_FIFO_ID_FORMAT_A, IDTable2);
	//We would like to use a mask for ALL NM messages, but need t oknow the range
	//And how the masking works on this chip before we use it...
	//FLEXCAN_DRV_SetRxIndividualMask(CAN_INST_1,FLEXCAN_MSG_ID_EXT , );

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

/***************************************************
*			Start CODE
*
*			Initialize the CAN 1 interface for FIFO receive operation
*
**************************************************/

	CAN2_Rec_Init();

	for( ;; )
	{
		if (sleep_flag == SLEEPING)
		{
			xTimerStart(xOneShotTimer,0);
			sleep_flag = WAKEING;
		}

		xTimerReset(xOneShotTimer2,0);

/* Start receive data after a Rx FIFO interrupt occurs */
		FLEXCAN_DRV_RxFifo(CAN_INST_2, &recievedData);

/* Wait until the previous FlexCAN receive is completed */
		while(FLEXCAN_DRV_GetTransferStatus(CAN_INST_2, STATUS1_RX_MB) == STATUS_BUSY);

// copy data from CAN message to message structure for processing by the following code
		messageStruct.messageID = recievedData.msgId;
// TODO: FIx length from hard define of 8
		memcpy (&messageStruct.data,&recievedData.data,8);


		if(messageStruct.messageID == PARENT_CHILD1_ID)
		{
			if (getECPRole() == ECP_CHILD_1) {
				isotp_on_can_message(&g_Can2PtoC1Link, (uint8_t*)&recievedData.data, 8);
			}
		}
		if(messageStruct.messageID == PARENT_CHILD2_ID)
		{
			if (getECPRole() == ECP_CHILD_2) {
				isotp_on_can_message(&g_Can2PtoC2Link, (uint8_t*)&recievedData.data, 8);
			}
		}
		else if(messageStruct.messageID == CHILD1_PARENT_ID)
		{

			if (getECPRole() == ECP_PARENT) {
				isotp_on_can_message(&g_Can2PtoC1Link, (uint8_t*)&recievedData.data, 8);
			}
		}
		else if(messageStruct.messageID == CHILD2_PARENT_ID)
		{
			if (getECPRole() == ECP_PARENT) {
				isotp_on_can_message(&g_Can2PtoC2Link, (uint8_t*)&recievedData.data, 8);
			}

		}

		else if(messageStruct.messageID == ECP_CAL)
		{

		}
		else if(messageStruct.messageID == FunCanID)
		{

		}
		else if(messageStruct.messageID == PhyCanReqID)
		{

		}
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

	//while the condition is true, perform these tasks.

	while(1)
	{
		//only send the status if we are fully awake, incase the task happens to run when transtioning...
		if(AWAKE == sleep_flag)
		{

		/*send ECP_C01 message*/
		FLEXCAN_DRV_Send(
			CAN_INST_2,
			STATUS1_TX_MB,
		    &statData1,
		    ECP_C01_ID,
			(uint8_t*)&epc_c01.data);

		/*send ECP_C02 message*/
		FLEXCAN_DRV_Send(
			CAN_INST_2,
			STATUS2_TX_MB,
		    &statData2,
		    ECP_C02_ID,
			(uint8_t*)&epc_c02.data);
		}
//	Wait for 100ms ish to send next status messages
		vTaskDelay(STATUS1_CYCLE_TIME);
	}
}


int SendUdsMessageCAN2(const uint32_t arbitration_id,
		 const uint8_t* data, const uint8_t size)
{
	return FLEXCAN_DRV_Send(
					CAN_INST_2,
					STATUS3_TX_MB,
					&statData3,
					arbitration_id,
					data);
}
