/*
 * CAN1.c
 *
 * Edited by R. Bailey
 * 3/21/19
 *
 *
 * Edited by Chris Nee
 * 2/6/19
 *
 *  Created on: Jan 8, 2019
 *      Author: dskinner
 */

#include "string.h"
#include "FreeRTOS.h"
#include "flexcan_driver.h"
#include "CAN1.h"
#include "ADC.h"
#include "utilities.h"
#include "ECP_MASTER_DEFS.h"
#include "canCom1.h"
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
#include "SEGGER_SYSVIEW.h"


/*--Defines--*/

#define CAN_INST_2 1	/*CAN instance 2 (channel 2) TODO need better way to do this */
//TODO: THESE NEED TO BE SETUP SO THEY MATCH THE CHECK IN FLEXCAN_SetTxMsgBuff()
//If we increase the size of the RX filters table it will cause an overflow and never send stat message
#define STATUS1_TX_MB 12	/*Status 1  Message Buffer*/
#define STATUS2_TX_MB 13 /*Status 2 Message Buffer*/
#define STATUS3_TX_MB 14 /*Status 2 Message Buffer*/
#define STATUS4_TX_MB 15 /*Status 2 Message Buffer*/
#define STATUS1_RX_MB 0	/*Status 1  Message Buffer*/

#define mainONE_SHOT_TIMER_PERIOD pdMS_TO_TICKS( 5000 )
#define mainONE_SHOT_TIMER_PERIOD2 pdMS_TO_TICKS( 2000 )
#define mainmMtimerPeriod pdMS_TO_TICKS( 1 )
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
    flash_callback_t pCallBack;




/* Data source for program operation */
#define BUFFER_SIZE         0x100u          /* Size of data source */
uint8_t sourceBuffer[BUFFER_SIZE];

/* Function declarations */
void CCIF_Handler(void);


/*--Global Variables--*/
TaskHandle_t StatusHandle;
uint8_t functionStatus[CAL_VARIENTS+1];
uint8_t digitalStatus[6] = {0};
flexcan_data_info_t statData;

QueueHandle_t xQueue1;
port_interrupt_config_t temp;
pins_channel_type_t temp1;
pins_channel_type_t temp2;
uint8_t intcounter,beenhere1,beenhere2,beenhere3;

status_t MCALstatus;
flexcan_data_info_t statData1, statData2, statData3, statData4;
uint8_t payload1[8], payload2[8], payload3[8];


/*
 * Global variables - task handles
 */

static uint32_t msTimer_time;
/*
TaskHandle_t	can1_send;
TaskHandle_t	can1_rec;
TaskHandle_t	convert_acd;
TaskHandle_t	valve_tran;
TaskHandle_t	valve_state;
*/


const flexcan_user_config_t canCom1_Config_freez = {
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

const flexcan_user_config_t canCom1_Config_disable = {
    .fd_enable = false,
    .pe_clock = FLEXCAN_CLK_SOURCE_OSC,
    .max_num_mb = 16,
    .num_id_filters = FLEXCAN_RX_FIFO_ID_FILTERS_8,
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



/*--Prototypes--*/
void checkForValve(uint8_t ,  controlTypeNames );

/*--CODE--*/


/*
 * Interrupt service routine for sleep - serviced the PTE4 interrupt generated
 * by activity on the CAN bus when we are asleep
 */
void SleepISR(void)
{
    /* Clear button IRQ flag */
    PINS_DRV_ClearPortIntFlagCmd(PORTE);

    //When the Wake on pin ISR happens we just clear the IRQ
    //The code will than excute directly after the _WFI call that put the MCU to sleep.
    //The wake up code should all be handled back in that functoin and not in this ISR.
}

/*
 * timer service routine for sleep delay
 */
static void prvOneShotTimerCallback2( TimerHandle_t xTimer )
{
#ifndef FLASHLOADER
// set the sleep flag to go to sleep state which tells the idle task to put the ECP to sleep
//	sleep_flag=GO_TO_SLEEP;
	if(sleep_flag == GO_TO_SLEEP)
	{
// suspend all tasks.  this will force the scheduler to run the idle task
// which put us to sleep

		vTaskSuspend(can1_send);
		vTaskSuspend(convert_acd);
		vTaskSuspend(valve_tran);
		vTaskSuspend(valve_state);
		vTaskSuspend(can1_rec);
		vTaskSuspend(can2_rec);
		vTaskSuspend(ECP_UDS1);
	}
	//xTimerStop(xOneShotTimer2,0);
#endif
}

/*
 * timer service routine for sleep/wakeup verification
 */
static void prvOneShotTimerCallback( TimerHandle_t xTimer )
{
#ifndef FLASHLOADER
	if(sleep_flag == WAKEING)
	{
		beenhere3++;
// set the sleep flag to go to sleep state which tells the idle task to put the ECP to sleep
		sleep_flag=GO_TO_SLEEP;
// suspend this task.  this will force the scheduler to run the idle task
// which put us to sleep
		vTaskSuspend(can1_send);
		vTaskSuspend(convert_acd);
		vTaskSuspend(valve_tran);
		vTaskSuspend(valve_state);
		vTaskSuspend(can1_rec);
		vTaskSuspend(can2_rec);
		vTaskSuspend(ECP_UDS1);
		//xTimerStop(xOneShotTimer,0);
	}
#endif
}

void prvMsTimerCallback( TimerHandle_t mstimer )
{
	msTimer_time++;
}


void GoToSleep(void)
{
/*
* this procedure puts the ECP to sleep and wakes on transition (high to low) on the CAN receive pin.
* the following are the steps required
* 		1)	Deinit CAN
* 		3)	Set CAN receive pin to interrupt on transition to low
* 		4)	set power system to VLPS
* 	the system should be asleep
*/

// DEBUG stuff - remove for flight
	temp = PINS_DRV_GetPinIntSel(PORTE,4);
	temp1 = PINS_DRV_GetPinsDirection(PTE);
	temp2 = PINS_DRV_ReadPins(PTE);
	//Pulling the PortE config so we can write it back on wake
	uint32_t temp3 = PORTE->PCR[4];


	// kill the CAN interface
	MCALstatus = FLEXCAN_DRV_Deinit(CAN_INST_1);
	MCALstatus = FLEXCAN_DRV_Deinit(CAN_INST_2);

	//Put the CAN Transceivers into standby mode before enabling the IRQ
	//If it is on, noise on the line fires the RX pin IRQ
	PINS_DRV_WritePin(PTE, 3, 1);

	//set and enable the interrupt for the CAN rx pin.  Enable high to low transition for an interrupt
	//this sets PortE4 to be a GPIO instead of CAN. will need set back before using CAN
	PINS_DRV_SetMuxModeSel(PORTE, 4, PORT_MUX_AS_GPIO);

	PINS_DRV_SetPinIntSel(PORTE, 4, PORT_INT_FALLING_EDGE);
	PINS_DRV_ClearPinIntFlagCmd(PORTE, 4);
	PINS_DRV_ClearPortIntFlagCmd(PORTE);
	//enable the system level IRQ for portE
	INT_SYS_EnableIRQ(PORTE_IRQn);

	//Disable the Systick timer so the MCU does not wake up in a short time
	/* Stop and clear the SysTick. */
	S32_SysTick->CSR = 0;
	S32_SysTick->CVR = 0;

	//clear any pending systick irq
	S32_SCB->ICSR = S32_SCB_ICSR_PENDSTCLR(0);

// set sleep status to SLEEPING
	sleep_flag=SLEEPING;

// and finally set the power system to VLPS - "sleep deeply" and wait for an interrupt generated by
// a high to low transition on CAN receive pin
	retV = POWER_SYS_SetMode(VLPS, POWER_MANAGER_POLICY_AGREEMENT);

	//This is setting the CAN pin back to be used for CAN
	PORTE->PCR[4] = temp3;
	PINS_DRV_ClearPinIntFlagCmd(PORTE, 4);
	PINS_DRV_ClearPortIntFlagCmd(PORTE);

	//This pulls the CAN Transceivers out of standby
	PINS_DRV_WritePin(PTE, 3, 0);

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
    isotp_init_link(&g_C2BcastLink, PARENT_BROADCAST_ID,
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


/*
 * Function: CAN1_Init
 * Input: 	none
 * Return: 	AppStatus - did function succeed?
 * Notes: 	Setup CAN1 to operate on DTNA Exterior CAN
 */

AppStatusTypeDef CAN1_Init(void)
{
	AppStatusTypeDef AppStatus = APP_OK;
	status_t MCALstatus;
	BaseType_t RTOSstatus;

	beenhere1 = 0;
	beenhere2 = 0;
	beenhere3 = 0;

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

    MCALstatus = FLEXCAN_DRV_ConfigTxMb(CAN_INST_1, STATUS1_TX_MB, &statData1, ECP_C01_ID);
    MCALstatus = FLEXCAN_DRV_ConfigTxMb(CAN_INST_1, STATUS2_TX_MB, &statData2, ECP_C02_ID);
    MCALstatus = FLEXCAN_DRV_ConfigTxMb(CAN_INST_1, STATUS3_TX_MB, &statData3, PhyCanRspID);
    MCALstatus = FLEXCAN_DRV_ConfigTxMb(CAN_INST_1, STATUS4_TX_MB, &statData4, IMI_stest_ID);

	/*init using NXP libraries*/
	MCALstatus = FLEXCAN_DRV_Init(CAN_INST_1, &canCom1_State, &canCom1_InitConfig0);

    INT_SYS_InstallHandler(PORTE_IRQn, SleepISR, (isr_t *)0);


    /* Create the one shot timer, storing the handle to the created timer in xOneShotTimer. */
    xOneShotTimer = xTimerCreate(
    /* Text name for the software timer - not used by FreeRTOS. */
    "5Second",
    /* The software timer's period in ticks. */
    mainONE_SHOT_TIMER_PERIOD,
    /* Setting uxAutoRealod to pdFALSE creates a one-shot software timer. */
    pdFALSE,
    /* This example does not use the timer id. */
    0,
    /* The callback function to be used by the software timer being created. */
    prvOneShotTimerCallback );

    /* Create the one shot timer, storing the handle to the created timer in xOneShotTimer. */
    xOneShotTimer2 = xTimerCreate(
    /* Text name for the software timer - not used by FreeRTOS. */
    "2Second",
    /* The software timer's period in ticks. */
    mainONE_SHOT_TIMER_PERIOD2,
    /* Setting uxAutoRealod to pdFALSE creates a one-shot software timer. */
    pdFALSE,
    /* This example does not use the timer id. */
    0,
    /* The callback function to be used by the software timer being created. */
    prvOneShotTimerCallback2 );



	if(STATUS_SUCCESS != MCALstatus)
	{
		AppStatus = APP_ERROR;
	}
	return AppStatus;
}

/*
 * Function: CAN1_Rec_Init
 * Input: 	none
 * Return: 	none
 * Notes: 	Setup FIFO receive ID's to operate on DTNA Exterior CAN
 */
void CAN1_Rec_Init(void)
{
	// set ID table elements, specifies an IDs to be used as acceptance criteria for the FIFO
	const flexcan_id_table_t IDTable[] = {
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = SCA_C23_AR_ID
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = PhyCanReqID
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = XMC_C12_ID
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = SCA_C2			// DEBUG - remove for flight
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = FunCanID
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = ECP_CAL
			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = NM_APPL_NWT_ID
			},

			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = NM_ECP_RX_ID
			}
			/*			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = NM_SCA

			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = NM_CGW

			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = NM_CLCS

			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = NM_EAPU

			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = NM_ASA

			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = NM_SCH

			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = NM_BESO

			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = NM_APS

			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = NM_RPS

			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = NM_MUX4

			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = NM_MUX5

			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = NM_MUX7

			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = NM_EHPS2

			},
			{
					.isRemoteFrame = 0U,
					.isExtendedFrame = true,
					.id = NM_EHPS3
			} */

	};


	FLEXCAN_DRV_ConfigRxFifo(CAN_INST_1, FLEXCAN_RX_FIFO_ID_FORMAT_A, IDTable);

	FLEXCAN_DRV_SetRxMaskType(CAN_INST_1,FLEXCAN_RX_MASK_INDIVIDUAL );
	ret = FLEXCAN_DRV_SetRxIndividualMask(CAN_INST_1, FLEXCAN_MSG_ID_EXT , 6 , 0x1FFFFF00);

}

/*
 * Task: CAN1_RecieveMessage
 * Input: 	vTaskCreate argument
 * Return: 	none
 * Notes: 	task for periodically checking for a received message and
 *			sending it forward on the task queue
 */
void CAN1_RecieveMessage(void * parameters)
{
	status_t rxStatus2;
	xQueue1 = ( QueueHandle_t) parameters;

	canMessageType messageStruct;
	flexcan_msgbuff_t recievedData;
	uint8_t bitFieldValue;

/***************************************************
*			Start CODE
*
*			Initialize the CAN 1 interface for FIFO receive operation
*
**************************************************/

	CAN1_Rec_Init();

//Setup the on boot sleep time out
//	sleep_flag=GO_TO_SLEEP;
//	xTimerStart(xOneShotTimer2,1);

	for( ;; )
	{

		//if we woke up from sleeping start the 5 second to go back to sleep
		if (sleep_flag == SLEEPING)
		{
			xTimerStart(xOneShotTimer,1);
			sleep_flag = WAKEING;
		}

		WhoAmI = utillities_GetEcpBankId();

/* Start receive data after a Rx FIFO interrupt occurs */
		FLEXCAN_DRV_RxFifo(CAN_INST_1, &recievedData);

/* Wait until the previous FlexCAN receive is completed */
		while(FLEXCAN_DRV_GetTransferStatus(CAN_INST_1, STATUS1_RX_MB) == STATUS_BUSY);

// copy data from CAN message to message structure for processing by the following code
		messageStruct.messageID = recievedData.msgId;
// TODO: FIx length from hard define of 8
		memcpy (&messageStruct.data,&recievedData.data,8);
		beenhere1++;
		bitFieldValue = 0;

		if(messageStruct.messageID == SCA_C23_AR_ID)
		{
			bitFieldValue = messageStruct.data.data0_32bits.sca_c23_ar.values.CRC_SG_SCA_C23_AR_Pkt;
			//do nothing with this for now

			bitFieldValue = messageStruct.data.data0_32bits.sca_c23_ar.values.SQC_SG_SCA_C23_AR_Pkt;
			//do nothing with this for now


			bitFieldValue = messageStruct.data.data0_32bits.sca_c23_ar.values.SuspDmpApplySol_Cmd_SCA;
			checkForValve(bitFieldValue, SuspDmpApplySol_Cmd_SCA);
			bitFieldValue = messageStruct.data.data0_32bits.sca_c23_ar.values.SuspDmpRaiseSol_Cmd_SCA;
			checkForValve(bitFieldValue, SuspDmpRaiseSol_Cmd_SCA);
			bitFieldValue = messageStruct.data.data0_32bits.sca_c23_ar.values.SuspDmpRelsSol_Cmd_SCA;
			checkForValve(bitFieldValue, SuspDmpRelsSol_Cmd_SCA);
			bitFieldValue = messageStruct.data.data0_32bits.sca_c23_ar.values.PTO_3_Sol_Cmd_SCA;
			checkForValve(bitFieldValue, PTO_3_Sol_Cmd_SCA);
			bitFieldValue = messageStruct.data.data0_32bits.sca_c23_ar.values.PTO_2_Sol_Cmd_SCA;
			checkForValve(bitFieldValue, PTO_2_Sol_Cmd_SCA);
			bitFieldValue = messageStruct.data.data0_32bits.sca_c23_ar.values.PTO_1_Sol_Cmd_SCA;
			checkForValve(bitFieldValue, PTO_1_Sol_Cmd_SCA);
			bitFieldValue = messageStruct.data.data0_32bits.sca_c23_ar.values.KPinRelSol_Cmd_SCA;
			checkForValve(bitFieldValue, KPinRelSol_Cmd_SCA);
			bitFieldValue = messageStruct.data.data0_32bits.sca_c23_ar.values.DiffLkRA3_Sol_Cmd_SCA;
			checkForValve(bitFieldValue, DiffLkRA3_Sol_Cmd_SCA);
			//start bits 32 - 64
			bitFieldValue = messageStruct.data.data32_64bits.sca_c23_ar.values.DiffLkRA2_Sol_Cmd_SCA;
			checkForValve(bitFieldValue, DiffLkRA2_Sol_Cmd_SCA);
			bitFieldValue = messageStruct.data.data32_64bits.sca_c23_ar.values.DiffLkRA1_Sol_Cmd_SCA;
			checkForValve(bitFieldValue, DiffLkRA1_Sol_Cmd_SCA);
			bitFieldValue = messageStruct.data.data32_64bits.sca_c23_ar.values.DiffLkIAR_Sol_Cmd_SCA;
			checkForValve(bitFieldValue, DiffLkIAR_Sol_Cmd_SCA);
			bitFieldValue = messageStruct.data.data32_64bits.sca_c23_ar.values.DiffLkIAF_Sol_Cmd_SCA;
			checkForValve(bitFieldValue, DiffLkIAF_Sol_Cmd_SCA);
			bitFieldValue = messageStruct.data.data32_64bits.sca_c23_ar.values.AirSldFthWhlSol_Cmd_SCA;
			checkForValve(bitFieldValue, AirSldFthWhlSol_Cmd_SCA);
			bitFieldValue = messageStruct.data.data32_64bits.sca_c23_ar.values.ActvLubMgmtSol_Cmd_SCA;
			checkForValve(bitFieldValue, ActvLubMgmtSol_Cmd_SCA);
			bitFieldValue = messageStruct.data.data32_64bits.sca_c23_ar.values.BrkChkSol_Dmd_SCA;
			checkForValve(bitFieldValue,  BrkChkSol_Cmd_SCA);
			bitFieldValue = messageStruct.data.data32_64bits.sca_c23_ar.values.PTO_1_SolOff_Cmd_SCA;
			checkForValve(bitFieldValue, PTO_1_SolOff_Cmd_SCA);
			bitFieldValue = messageStruct.data.data32_64bits.sca_c23_ar.values.PTO_2_SolOff_Cmd_SCA;
			checkForValve(bitFieldValue, PTO_2_SolOff_Cmd_SCA);
			bitFieldValue = messageStruct.data.data32_64bits.sca_c23_ar.values.PTO_3_SolOff_Cmd_SCA;
			checkForValve(bitFieldValue, PTO_3_SolOff_Cmd_SCA);

			bitFieldValue = messageStruct.data.data32_64bits.sca_c23_ar.values.OptAirSw1_Cmd_SCA;
			checkForValve(bitFieldValue, OptAirSw1_Cmd_SCA);
			bitFieldValue = messageStruct.data.data32_64bits.sca_c23_ar.values.OptAirSw2_Cmd_SCA;
			checkForValve(bitFieldValue, OptAirSw2_Cmd_SCA);

			bitFieldValue = messageStruct.data.data32_64bits.sca_c23_ar.values.WnchBrkSol_Cmd_SCA;
			checkForValve(bitFieldValue, WnchBrkSol_Cmd_SCA);
			bitFieldValue = messageStruct.data.data32_64bits.sca_c23_ar.values.TrlrHldSol_Cmd_SCA;
			checkForValve(bitFieldValue, TrlrHldSol_Cmd_SCA);
		}
		else if(messageStruct.messageID == XMC_C09_AR_ID)
		{

		}
		else if(messageStruct.messageID == XMC_C12_ID)
		{
			bitFieldValue = messageStruct.data.data0_32bits.xmc_c12.values.TwoSpdAxleSol_Cmd_XMC;
			checkForValve(bitFieldValue, TwoSpdAxleSol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data0_32bits.xmc_c12.values.TGB_FA_PrtSol_Cmd_XMC;
			checkForValve(bitFieldValue, TGB_FA_PrtSol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data0_32bits.xmc_c12.values.TGB_RA_PrtSol_Cmd_XMC;
			checkForValve(bitFieldValue, TGB_RA_PrtSol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data0_32bits.xmc_c12.values.TGB_HiRngPrtSol_Cmd_XMC;
			checkForValve(bitFieldValue, TGB_HiRngPrtSol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data0_32bits.xmc_c12.values.TGB_LoRngPrtSol_Cmd_XMC;
			checkForValve(bitFieldValue, TGB_LoRngPrtSol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data0_32bits.xmc_c12.values.TGB_NeuRngPrtSol_Cmd_XMC;
			checkForValve(bitFieldValue, TGB_NeuRngPrtSol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data0_32bits.xmc_c12.values.TGB_FA_Sol_Cmd_XMC;
			checkForValve(bitFieldValue, TGB_FA_Sol_Cmd_XMC);
			//start bits 32 - 64
			bitFieldValue = messageStruct.data.data32_64bits.xmc_c12.values.TGB_RA_Sol_Cmd_XMC;
			checkForValve(bitFieldValue, TGB_RA_Sol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data32_64bits.xmc_c12.values.TGB_HiRngSol_Cmd_XMC;
			checkForValve(bitFieldValue, TGB_HiRngSol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data32_64bits.xmc_c12.values.TGB_LoRngSol_Cmd_XMC;
			checkForValve(bitFieldValue, TGB_LoRngSol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data32_64bits.xmc_c12.values.TGB_NeuRngSol_Cmd_XMC;
			checkForValve(bitFieldValue, TGB_NeuRngSol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data32_64bits.xmc_c12.values.LiftAxle1Sol_Cmd_XMC;
			checkForValve(bitFieldValue, LiftAxle1Sol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data32_64bits.xmc_c12.values.LiftAxle2Sol_Cmd_XMC;
			checkForValve(bitFieldValue, LiftAxle2Sol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data32_64bits.xmc_c12.values.LiftAxle3Sol_Cmd_XMC;
			checkForValve(bitFieldValue, LiftAxle3Sol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data32_64bits.xmc_c12.values.LiftAxle4Sol_Cmd_XMC;
			checkForValve(bitFieldValue, LiftAxle4Sol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data32_64bits.xmc_c12.values.AuxTxUndrDrvPrtSol_Cmd_XMC;
			checkForValve(bitFieldValue, AuxTxUndrDrvPrtSol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data32_64bits.xmc_c12.values.AuxTxLoPrtSol_Cmd_XMC;
			checkForValve(bitFieldValue, AuxTxLoPrtSol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data32_64bits.xmc_c12.values.AuxTxNeuPrtSol_Cmd_XMC;
			checkForValve(bitFieldValue, AuxTxNeuPrtSol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data32_64bits.xmc_c12.values.AuxTxOverDrvPrtSol_Cmd_XMC;
			checkForValve(bitFieldValue, AuxTxOverDrvPrtSol_Cmd_XMC);
			bitFieldValue = messageStruct.data.data32_64bits.xmc_c12.values.AuxTxHiPrtSol_Cmd_XMC;
			checkForValve(bitFieldValue, AuxTxHiPrtSol_Cmd_XMC);

		}
		//We want all NM messageID's
		else if((messageStruct.messageID & 0xffffff00) == 0x18ff8000)
		{

			IMI_NM_can((canMessageType*)&messageStruct);

		}
		else if(messageStruct.messageID == ECP_CAL)
		{
			uint8_t solenoidMap[SOLENOID_MAP_SIZE];
			solenoidMap[0] = messageStruct.data.data0_32bits.ecp_cal.values.Sol_Cal1;
			solenoidMap[1] = messageStruct.data.data0_32bits.ecp_cal.values.Sol_Cal2;
			solenoidMap[2] = messageStruct.data.data0_32bits.ecp_cal.values.Sol_Cal3;
			solenoidMap[3] = messageStruct.data.data0_32bits.ecp_cal.values.Sol_Cal4;
			solenoidMap[4] = messageStruct.data.data32_64bits.ecp_cal.values.Sol_Cal5;
			solenoidMap[5] = messageStruct.data.data32_64bits.ecp_cal.values.Sol_Cal6;

	// This is really ugly but good enough for now to remember the delay prior to sleep
			solenoidMap[19] = messageStruct.data.data32_64bits.ecp_cal.values.Ignition_Time_Cal;

			ConfigSettings_SetSolenoidMap(solenoidMap);

			for(uint32_t i = 0; i < TOT_NUM_SOLINOIDS; i++)
			{
				//for each in the VEPSING table check if this valve exists in the ECP
					valveCurrentStates[i].valveState = VALVE_UNKNOWN;
					valveCurrentStates[i].valveTransitionState = VALVE_IDLE;
					valveCurrentStates[i].controlName = solenoidMap[i];
			}
			if ( solenoidMap[19] > 0)
			{
				temp1 = pdMS_TO_TICKS( solenoidMap[19]*1000 );

			}
			else
			{
				temp1 = pdMS_TO_TICKS( 10 );

			}

			xTimerChangePeriod(xOneShotTimer2, temp1 ,0);
		}
		else if(messageStruct.messageID == FunCanID)
		{
			isotp_on_can_message(&g_funclink, (uint8_t*)&recievedData.data, 8);
		}
		else if(messageStruct.messageID == PhyCanReqID)
		{
			isotp_on_can_message(&g_phylink, (uint8_t*)&recievedData.data, 8);
		}

		//A value of zero allows another task to run, but will come back to this one the others are done.
		vTaskDelay(0);
	}
}

/***************************************************************************
 *
 *	takes in a message command (containing command name) and a bitfield value
 *	if command was found in the VEPSING table, a message command is sent to the queue
 *
 ******************************************************************************/
void checkForValve(uint8_t bitFieldValue, controlTypeNames commandName)
{

	controlTypeNames solenoidControlName;
	valveStartParam controlMessage;
	BaseType_t sent;

	uint8_t solenoidMap[SOLENOID_MAP_SIZE];
	ConfigSettings_GetSolenoidMap(solenoidMap);

	for(uint32_t i = 0; i < NUM_SOLENOIDS; i++)
	{
		if(solenoidMap[i] != NONE )
		{
			if(solenoidMap[i] == commandName
					&& ( bitFieldValue == DISENGG || bitFieldValue == ENGG)) //control name matches the valve
			{
				controlMessage.Valve = i;	// loop counter+1 represents the valve number

				if(bitFieldValue == DISENGG)
				{
					controlMessage.ValveDir = VALVE_CLOSED;
				}
				else
				{
					controlMessage.ValveDir = VALVE_OPEN;
				}

				if (i<6)
				{
					// Check to see if the valve is in the correct commanded state
					if (valveCurrentStates[i].valveState != controlMessage.ValveDir)
					{
						beenhere2++;
						UBaseType_t number = uxQueueMessagesWaiting( xQueue1 );
						sent = xQueueSend( xQueue1, &controlMessage, 0 );	// valve states are different so send the command to valves.c
					}
				} else if (i>5 && i<12)
				{
					// Check to see if the valve is in the correct commanded state
					if (valveCurrentStates[i].valveState != controlMessage.ValveDir)
					{
						beenhere2++;
						CAN2_SendChild1Message(controlMessage.Valve ,controlMessage.ValveDir);
					}
				} else
				{
					beenhere2++;
					CAN2_SendChild2Message(controlMessage.Valve ,controlMessage.ValveDir);
				}


			}
		}
	}

}


/***************************************************************************
 *
 *
 ******************************************************************************/
void checkForValve_Child1(uint8_t ValveNum, uint8_t ValveDir)
{
	valveStartParam controlMessage;
	BaseType_t sent;

	controlMessage.Valve = ValveNum-6;	// loop counter+1 represents the valve number
	controlMessage.ValveDir = ValveDir;

	UBaseType_t number = uxQueueMessagesWaiting( xQueue1 );
	sent = xQueueSend( xQueue1, &controlMessage, 0 );	// valve states are different so send the command to valves.c
}

/***************************************************************************
 *
 *
 ******************************************************************************/
void checkForValve_Child2(uint8_t ValveNum, uint8_t ValveDir)
{
	valveStartParam controlMessage;
	BaseType_t sent;

	controlMessage.Valve = ValveNum-12;	// loop counter+1 represents the valve number
	controlMessage.ValveDir = ValveDir;

	beenhere2++;
	UBaseType_t number = uxQueueMessagesWaiting( xQueue1 );
	sent = xQueueSend( xQueue1, &controlMessage, 0 );	// valve states are different so send the command to valves.c
}



void initVEPS()
{
	/* Define the Physical ID's
	** This would be located in flash later
	*/
	ecp_ids[0].isActive = true;
	ecp_ids[0].physicalID = 0xF1F1;
//	ecp_ids[0].functionalID = 0xA68403023;
	ecp_ids[1].isActive = true;
	ecp_ids[1].physicalID = 0xF3F3;
	ecp_ids[2].isActive = true;
	ecp_ids[2].physicalID = 0xF4F4;

	for(int i = 3; i < NUM_ECPS; i++)
	{
		ecp_ids[i].physicalID = 0;
		ecp_ids[i].isActive = false;
	}

	//define the local physical ID of the ECP
	physicalID = ecp_ids[0].physicalID;
//	functionalID = 0xA68403023;

	uint8_t solenoidMap[SOLENOID_MAP_SIZE];
	ConfigSettings_GetSolenoidMap(solenoidMap);

	// This is really ugly but good enough for now to remember the delay prior to sleep
	if ( solenoidMap[19] > 0)
	{
		temp1 = pdMS_TO_TICKS( solenoidMap[19]*1000 );

	}
	else
	{
		temp1 = pdMS_TO_TICKS( 1000 );

	}

			xTimerChangePeriod(xOneShotTimer2, temp1 ,0);

    initVEPSMap();

}


/*
 * Task: CAN1_SendStatus
 * Input: 	vTaskCreate argument
 * Return: 	none
 * Notes: 	task for periodically sending the status of the ECP
 */
void CAN1_SendStatus(void * argument)
{

	//while the condition is true, perform these tasks.

	while(1)
	{
		//only send the status if we are fully awake, incase the task happens to run when transtioning...
		if(AWAKE == sleep_flag)
		{
		epc_c01.data.data0_32bits.ecpcan1.values.WnchBRKSol_Stat_ECP = get_status(WnchBrkSol_Stat_ECP);
		epc_c01.data.data0_32bits.ecpcan1.values.TrlrHldSol_Stat_ECP = get_status(TrlrHldSol_Stat_ECP);
		epc_c01.data.data0_32bits.ecpcan1.values.SuspDmpApplySol_Stat_ECP = get_status(SuspDmpApplySol_Stat_ECP);
		epc_c01.data.data0_32bits.ecpcan1.values.SuspDmpRaiseSol_Stat_ECP = get_status(SuspDmpRaiseSol_Stat_ECP);
		epc_c01.data.data0_32bits.ecpcan1.values.SuspDmpRelsSol_Stat_ECP = get_status(SuspDmpRelsSol_Stat_ECP);
		epc_c01.data.data0_32bits.ecpcan1.values.PTO_3_Sol_Stat_ECP = get_status(PTO_3_Sol_Stat_ECP);
		epc_c01.data.data0_32bits.ecpcan1.values.PTO_2_Sol_Stat_ECP = get_status(PTO_2_Sol_Stat_ECP);
		epc_c01.data.data0_32bits.ecpcan1.values.PTO_1_Sol_Stat_ECP = get_status(PTO_1_Sol_Stat_ECP);
		epc_c01.data.data0_32bits.ecpcan1.values.KPinRelSol_Stat_ECP = get_status(KPinRelSol_Stat_ECP);
		epc_c01.data.data0_32bits.ecpcan1.values.DiffLkRA3_Sol_Stat_ECP = get_status(DiffLkRA3_Sol_Stat_ECP);

		epc_c01.data.data32_64bits.ecpcan1.values.DiffLkRA2_Sol_Stat_ECP = get_status(DiffLkRA2_Sol_Stat_ECP);
		epc_c01.data.data32_64bits.ecpcan1.values.DiffLkRA1_Sol_Stat_ECP = get_status(DiffLkRA1_Sol_Stat_ECP);
		epc_c01.data.data32_64bits.ecpcan1.values.DiffLkIAR_Sol_Stat_ECP = get_status(DiffLkIAR_Sol_Stat_ECP);
		epc_c01.data.data32_64bits.ecpcan1.values.DiffLkIAR2_Sol_Stat_ECP = get_status(DiffLkIAR2_Sol_Stat_ECP);

		epc_c01.data.data32_64bits.ecpcan1.values.AirSldFthWhlSol_stat_ECP = get_status(AirSldFthWhlSol_Stat_ECP);
		epc_c01.data.data32_64bits.ecpcan1.values.ActvLubMgmtSol_stat_ECP = get_status(ActvLubMgmtSol_Stat_ECP);
		epc_c01.data.data32_64bits.ecpcan1.values.BrkChkSol_Stat_ECP = get_status(BrkChkSol_Stat_ECP);
		epc_c01.data.data32_64bits.ecpcan1.values.AuxTxHiPrtSol_Stat_ECP = get_status(AuxTxHiPrtSol_Stat_ECP);

		epc_c01.data.data32_64bits.ecpcan1.values.AuxTxLoPrtSol_Stat_ECP = get_status(AuxTxLoPrtSol_Stat_ECP);
		epc_c01.data.data32_64bits.ecpcan1.values.AuxTxNeuPrtSol_Stat_ECP = get_status(AuxTxNeuPrtSol_Stat_ECP);
		epc_c01.data.data32_64bits.ecpcan1.values.AuxTxOvrPrtSol_Stat_ECP = get_status(AuxTxOvrDrvPrtSol_Stat_ECP);
		epc_c01.data.data32_64bits.ecpcan1.values.AuxTxUndrPrtSol_Stat_ECP = get_status(AuxTxUndrDrvPrtSol_Stat_ECP);

		epc_c01.data.data32_64bits.ecpcan1.values.LiftAxle1Sol_Stat_ECP = get_status(LiftAxle1Sol_Stat_ECP);
		epc_c01.data.data32_64bits.ecpcan1.values.LiftAxle2Sol_stat_ECP = get_status(LiftAxle2Sol_Stat_ECP);
		epc_c01.data.data32_64bits.ecpcan1.values.LiftAxle3Sol_stat_ECP = get_status(LiftAxle3Sol_Stat_ECP);
		epc_c01.data.data32_64bits.ecpcan1.values.LiftAxle4Sol_stat_ECP = get_status(LiftAxle4Sol_Stat_ECP);

		epc_c02.data.data0_32bits.ecpcan2.values.DigIn1_Stat_ECP = get_status(DigIn1_Stat_ECP);
		epc_c02.data.data0_32bits.ecpcan2.values.DigIn2_Stat_ECP = get_status(DigIn2_Stat_ECP);
		epc_c02.data.data0_32bits.ecpcan2.values.DigIn3_Stat_ECP = get_status(DigIn3_Stat_ECP);
		epc_c02.data.data0_32bits.ecpcan2.values.DigIn4_Stat_ECP = get_status(DigIn4_Stat_ECP);
		epc_c02.data.data0_32bits.ecpcan2.values.DigIn5_Stat_ECP = get_status(DigIn5_Stat_ECP);
		epc_c02.data.data0_32bits.ecpcan2.values.DigIn6_Stat_ECP = get_status(DigIn6_Stat_ECP);
		epc_c02.data.data0_32bits.ecpcan2.values.TGB_FA_PrtSol_Stat_ECP = get_status(TGB_FA_PrtSol_Stat_ECP);
		epc_c02.data.data0_32bits.ecpcan2.values.TGB_RA_PrtSol_Stat_ECP = get_status(TGB_RA_PrtSol_Stat_ECP);
		epc_c02.data.data0_32bits.ecpcan2.values.TGB_LoRngPrtSol_Stat_ECP = get_status(TGB_LoRngPrtSol_Stat_ECP);
		epc_c02.data.data0_32bits.ecpcan2.values.TGB_HiRngPrtSol_Stat_ECP = get_status(TGB_HiRngPrtSol_Stat_ECP);
		epc_c02.data.data0_32bits.ecpcan2.values.TGB_NeuRngPrtSol_Stat_ECP = get_status(TGB_NeuRngPrtSol_Stat_ECP);
		epc_c02.data.data0_32bits.ecpcan2.values.TwoSpdAxleSol_Stat_ECP = get_status(TwoSpdAxleSol_Stat_ECP);
		epc_c02.data.data0_32bits.ecpcan2.values.OptAirSol1_Stat_ECP = get_status(OptAirSol1_Stat_ECP);
		epc_c02.data.data0_32bits.ecpcan2.values.OptAirSol2_Stat_ECP = get_status(OptAirSol2_Stat_ECP );


		/*send ECP_C01 message*/
		FLEXCAN_DRV_Send(
			CAN_INST_1,
			STATUS1_TX_MB,
		    &statData1,
		    ECP_C01_ID,
			(uint8_t*)&epc_c01.data);

		/*send ECP_C02 message*/
		FLEXCAN_DRV_Send(
			CAN_INST_1,
			STATUS2_TX_MB,
		    &statData2,
		    ECP_C02_ID,
			(uint8_t*)&epc_c02.data);
		}
//	Wait for 100ms ish to send next status messages
		vTaskDelay(STATUS1_CYCLE_TIME);
	}
}


/*
 * Task: get_status
 * Input: 	controlName
 * Return: 	twobitValueDefines
 * Notes: 	This task receives the control name and returns the 2-bit status that will be inserted
 * 			into the ECP_C0x status messages
 */
twobitValueDefines	get_status(controlTypeNames controlName)
	{
	twobitValueDefines return_2_bit;
	ValveStateTypeDef	state;
	controlTypeNames indexName, CommandName;
	return_2_bit = SNA;		// Default value/status if there is no match in the VESPing tables
	for(uint32_t i = 0; i < NUM_Stat_Maps; i++)
		{
			indexName = solenoidIndexMap[i].ECPName;
			if (indexName == controlName)
			{
				CommandName = solenoidIndexMap[i].controlName;
				for(uint32_t j = 0; j < TOT_NUM_SOLINOIDS; j++)
				{
					if (CommandName == valveCurrentStates[j].controlName)
					{
						state = valveCurrentStates[j].valveState;
						switch(state)
						{
							case VALVE_OPEN:
								return return_2_bit = ENGG;
								break;
							case VALVE_CLOSED:
								return return_2_bit = DISENGG;
								break;
							case VALVE_UNKNOWN:
								return return_2_bit = SNA;
								break;
							case VALVE_ERR:
								return return_2_bit = ERR;
								break;
							default:
								break;
						}
					}
				}
			}
		}
		return return_2_bit;
	}


    /* required, this must send a single CAN message with the given arbitration
     * ID (i.e. the CAN message ID) and data. The size will never be more than 8
     * bytes. */
    int  isotp_user_send_can(const uint32_t arbitration_id,
                             const uint8_t* data, const uint8_t size)
    {

    	if ((arbitration_id == FunCanID) || ( arbitration_id == PhyCanRspID)) {
    		return FLEXCAN_DRV_Send(
    				CAN_INST_1,
    				STATUS3_TX_MB,
    			    &statData3,
					arbitration_id,
					data);
    	} else {
    		return FLEXCAN_DRV_Send(
    				CAN_INST_2,
    				STATUS3_TX_MB,
    			    &statData3,
					arbitration_id,
					data);
    	}
    }

    /* required, return system tick, unit is millisecond */
    uint32_t isotp_user_get_ms(void) {
        return  msTimer_time;
    }

    /* optional, provide to receive debugging log messages */
    void isotp_user_debug(const char* message, ...) {
        // ...
    }

int SendNmMessage(uint8_t MmMode , uint8_t DestinationID, uint8_t OpCodePt2)
    {
	payload3[0]=MmMode;
	payload3[1]=DestinationID;
	payload3[2]= OpCodePt2;
	payload3[3]=0;
	payload3[4]=0;

/*send IMI NM message*/
	return FLEXCAN_DRV_Send(
		CAN_INST_1,
		STATUS4_TX_MB,
	    &statData4,
		NM_ECP_RX_ID,
		payload3);

    }
