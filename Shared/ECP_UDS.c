/*
 * ECP_UDS.c
 *
 *  Created on: Jun 26, 2019
 *      Author: RBailey
 */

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
void	UDS_parse (uint8_t *, uint16_t *);


/*--Global Variables--*/
/* Alloc IsoTpLink statically in RAM */
IsoTpLink g_phylink, g_funclink;

int	ret;
uint16_t payload_size, out_size, tempp;

/* Allocate send and receive buffer statically in RAM */
uint8_t g_isotpPhyRecvBuf[512];
uint8_t g_isotpPhySendBuf[512];
/* currently functional addressing is not supported with multi-frame messages */
uint8_t g_isotpFuncRecvBuf[8];
uint8_t g_isotpFuncSendBuf[8];

/*--Prototypes--*/
void PositiveResponseMessageDiagnosticSessionControl(uint8_t);
void NegativeResponseMessageDiagnosticSessionControl(uint8_t);
void PositiveResponseMessageCommunicationControl(uint8_t);
void NegativeResponseMessageCommunicationControl(uint8_t);
void PositiveResponseMessageTesterPresent(uint8_t);
void NegativeResponseMessageTesterPresent(uint8_t);
void PositiveResponseMessageControlDTCSetting(uint8_t);
void NegativeResponseMessageControlDTCSetting(uint8_t);
void PositiveResponseMessageWriteDataByIdentifier(uint8_t,uint8_t);
void NegativeResponseMessageWriteDataByIdentifier(uint8_t);
/*--CODE--*/


/* RTOS task that constantly checks to see if a
*
 * Function: IMIUds
 * Input: 	RTOS parameters (none)
 * Return: 	none
 * Notes: 	Execute ISO-TP polling and check for received messages
 */

void IMI_UDS(void * argument)

{


payload_size = 0;

	UDSMode = DefaultSession;
	ComMode = EnableRxAndTx;
	TesterPresentStat = false;
	DTCSetting = On;


	for( ;; )
	{

    /* Poll link to handle multiple frame transmission */
    isotp_poll(&g_phylink);
    isotp_poll(&g_funclink);

    payload_size = 512;
    ret = isotp_receive(&g_phylink, g_isotpPhyRecvBuf, payload_size, &out_size);
    if (ISOTP_RET_OK == ret) {
    	UDS_parse(g_isotpPhyRecvBuf,&out_size);
        /* Handle physical addressing message */
    } else
    {
    	 payload_size = 8;
    }

    payload_size = 8;
    ret = isotp_receive(&g_funclink, g_isotpFuncRecvBuf, payload_size, &out_size);
    if (ISOTP_RET_OK == ret) {
        /* Handle functional addressing message */
    	UDS_parse(g_isotpFuncRecvBuf,&out_size);
    } else
    {
    	 payload_size = 0;
    }

	}
}


void	UDS_parse(uint8_t data[], uint16_t* Msg_Size )
{
	uint16_t	DataIdentifier,ServiceIdentifier;

	ServiceIdentifier = data[0];
	switch (ServiceIdentifier)
	{
		case WriteDataByIdentifier:
			DataIdentifier=data[1]*256 + data[2];
			switch (DataIdentifier)
			{
				case VESPTable:
					memcpy (solenoidMap,&data[3],(size_t)(*Msg_Size-3));

					address = flashSSDConfig.EERAMBase;
					size = sizeof(solenoidMap);
					ret = FLASH_DRV_EEEWrite(&flashSSDConfig, address, size, solenoidMap);
					DEV_ASSERT(STATUS_SUCCESS == ret);

					for(uint32_t i = 0; i < TOT_NUM_SOLINOIDS; i++)
					{
						//for each in the VEPSING table check if this valve exists in the ECP
							valveCurrentStates[i].valveState = VALVE_UNKNOWN;
							valveCurrentStates[i].valveTransitionState = VALVE_IDLE;
							valveCurrentStates[i].controlName = solenoidMap[i];
					}
					PositiveResponseMessageWriteDataByIdentifier(data[1], data[2]);
					break;
				default:
					NegativeResponseMessageWriteDataByIdentifier(RequestOutOfRange);
					break;
			}
		case DiagnosticSessionControl:
			switch (data[1])
			{
				case DefaultSessionPPR:
					UDSMode = DefaultSession;
					PositiveResponseMessageDiagnosticSessionControl(DefaultSessionPPR);
					break;
				case ProgrammingSessionPPR:
					UDSMode = ProgrammingSession;
					PositiveResponseMessageDiagnosticSessionControl(ProgrammingSessionPPR);
					break;
				case ExtendedDiagnosticSessionPPR:
					UDSMode = ExtendedDiagnosticSession;
					PositiveResponseMessageDiagnosticSessionControl(ExtendedDiagnosticSessionPPR);
					break;
				case ExtendedDiagnosticSessionNPPR:
					UDSMode = ExtendedDiagnosticSession;
					break;
				default:
					NegativeResponseMessageDiagnosticSessionControl(SubFunctionNotSupported);
					break;
			}
		case CommunicationControl:
			switch (data[1])
			{
				case EnableRxAndTxPPR:
					ComMode = EnableRxAndTx;
					PositiveResponseMessageCommunicationControl(EnableRxAndTxPPR);
					break;
				case EnableRxAndDisableTxPPR:
					ComMode = EnableRxAndDisableTx;
					PositiveResponseMessageCommunicationControl(EnableRxAndDisableTxPPR);
					break;
				case EnableRxAndTxNPPR:
					ComMode = EnableRxAndTx;
					break;
				default:
					NegativeResponseMessageCommunicationControl(SubFunctionNotSupported);
					break;
			}
		case TesterPresent:
			switch (data[1])
			{
				case TesterPresentPPR:
					TesterPresentStat = true;
					PositiveResponseMessageTesterPresent(TesterPresentPPR);
					break;
				case TesterPresentNPPR:
					TesterPresentStat = false;
					break;
				default:
					NegativeResponseMessageTesterPresent(SubFunctionNotSupported);
					break;
			}
		case ControlDtcSetting:
			switch (data[1])
			{
				case ControlDTCSettingOnPPR:
					DTCSetting = On;
					PositiveResponseMessageControlDTCSetting(ControlDTCSettingOnPPR);
					break;
				case ControlDTCSettingOffPPR:
					DTCSetting = Off;
					PositiveResponseMessageControlDTCSetting(ControlDTCSettingOffPPR);
					break;
				case ControlDTCSettingOnNPPR:
					DTCSetting = On;
					break;
				case ControlDTCSettingOffNPPR:
					DTCSetting = Off;
					break;
				default:
					NegativeResponseMessageControlDTCSetting(SubFunctionNotSupported);
					break;
			}

		default:
			NegativeResponseMessageTesterPresent(SubFunctionNotSupported);
			break;
	}
}

void PositiveResponseMessageDiagnosticSessionControl(uint8_t SubFunction)
{
	g_isotpPhySendBuf[0]= 0x50;
	g_isotpPhySendBuf[1]= SubFunction;
	g_isotpPhySendBuf[2]= 0;
	g_isotpPhySendBuf[3]= 20;
	g_isotpPhySendBuf[4]= 0;
	g_isotpPhySendBuf[5]= 20;
	payload_size = 6;
	ret = isotp_send(&g_phylink, g_isotpPhySendBuf, payload_size);
}

void NegativeResponseMessageDiagnosticSessionControl(uint8_t SubFunction)
{
	g_isotpPhySendBuf[0]= 0x7F;
	g_isotpPhySendBuf[1]= DiagnosticSessionControl;
	g_isotpPhySendBuf[2]= SubFunction;
	payload_size = 3;
	ret = isotp_send(&g_phylink, g_isotpPhySendBuf, payload_size);
}

void PositiveResponseMessageCommunicationControl(uint8_t SubFunction)
{
	g_isotpPhySendBuf[0]= 0x68;
	g_isotpPhySendBuf[1]= SubFunction;
	payload_size = 2;
	ret = isotp_send(&g_phylink, g_isotpPhySendBuf, payload_size);
}

void NegativeResponseMessageCommunicationControl(uint8_t SubFunction)
{
	g_isotpPhySendBuf[0]= 0x7F;
	g_isotpPhySendBuf[1]= CommunicationControl;
	g_isotpPhySendBuf[2]= SubFunction;
	payload_size = 3;
	ret = isotp_send(&g_phylink, g_isotpPhySendBuf, payload_size);
}

void PositiveResponseMessageTesterPresent(uint8_t SubFunction)
{
	g_isotpPhySendBuf[0]= 0x7E;
	g_isotpPhySendBuf[1]= SubFunction;
	payload_size = 2;
	ret = isotp_send(&g_phylink, g_isotpPhySendBuf, payload_size);
}

void NegativeResponseMessageTesterPresent(uint8_t SubFunction)
{
	g_isotpPhySendBuf[0]= 0x7F;
	g_isotpPhySendBuf[1]= TesterPresent;
	g_isotpPhySendBuf[2]= SubFunction;
	payload_size = 3;
	ret = isotp_send(&g_phylink, g_isotpPhySendBuf, payload_size);
}
void PositiveResponseMessageControlDTCSetting(uint8_t SubFunction)
{
	g_isotpPhySendBuf[0]= 0xC5;
	g_isotpPhySendBuf[1]= SubFunction;
	payload_size = 2;
	ret = isotp_send(&g_phylink, g_isotpPhySendBuf, payload_size);
}

void NegativeResponseMessageControlDTCSetting(uint8_t SubFunction)
{
	g_isotpPhySendBuf[0]= 0x7F;
	g_isotpPhySendBuf[1]= ControlDtcSetting;
	g_isotpPhySendBuf[2]= SubFunction;
	payload_size = 3;
	ret = isotp_send(&g_phylink, g_isotpPhySendBuf, payload_size);
}
void PositiveResponseMessageWriteDataByIdentifier(uint8_t msb, uint8_t lsb)
{
	g_isotpPhySendBuf[0]= 0x6E;
	g_isotpPhySendBuf[1]= msb;
	g_isotpPhySendBuf[2]= lsb;
	payload_size = 3;
	ret = isotp_send(&g_phylink, g_isotpPhySendBuf, payload_size);
}

void NegativeResponseMessageWriteDataByIdentifier(uint8_t SubFunction)
{
	g_isotpPhySendBuf[0]= 0x7F;
	g_isotpPhySendBuf[1]= WriteDataByIdentifier;
	g_isotpPhySendBuf[2]= SubFunction;
	payload_size = 3;
	ret = isotp_send(&g_phylink, g_isotpPhySendBuf, payload_size);
}
