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
// VANTEON ADDED
#include "UdsFlashProgramming.h"
#include "securityAccess.h"
// end VANTEON ADDED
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
// VANTEON ADDED
void PositiveResponseMessageSecurityAccess(uint8_t, uint16_t);
void NegativeResponseMessageSecurityAccess(uint8_t);
void PositiveResponseMessageWriteDataByIdentifier( uint16_t dataIdentifier);
// END VANTEON ADDED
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
    	tempp++;
    	 payload_size = 0;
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
	/* Required Variables */
	SecurityAccessResponse_t outputResponse;
	switch (data[0])
	{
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
				// VANTEON ADDED
			case SecurityAccess:
				// Security Access sub-functions described in table found in 10746 section 11.2
				switch (data[1])
				{
					// TODO QUestion does a test to see if in flash load mode need to be done, or compile time code?
					/* May want to consider calling security functions i.e SecurityAccessFlashProgramming(data)
					 * and let each function test the Security sub-function with each function returning 1 if handled or 0 if not.
					 * If handled the function would be responsible for sending the appropriate positive or negative response
					 */

					case SecurityAccessRequestSeedProgrammingPPR:
						// Requirements: UDS-646
						// Requirements: UDS-655 - Does this satisfy the requirement? Should same key be resent?
						// QUESTION on UDS 655 If two requests for seed come in prior to Send Key, which seed to to use?

						PositiveResponseMessageSecurityAccess(SecurityAccess, securityAccess_RequestSeed(SA_ECU_FLASH_MEMORY_REPROGRAMMING,&outputResponse));
						break;
					case SecurityAccessSendKeyProgrammingPPR:
						// Requirements UDS-648
						break;
					default:
						NegativeResponseMessageSecurityAccess(data[1]);
						break;
				}
			case WriteDataByIdentifier:
				{
					uint16_t dataIdentifier;

					/* May want to consider calling Write data functions i.e WriteSWFingerPrint(data)
					 * and let each function test the data Identifier with each function returning 1 if handled or 0 if not.
					 * If handled the function would be responsible for sending the appropriate positive or negative response
					 */
					dataIdentifier = ((uint16_t)data[1]) << 8 | ((uint16_t)data[2]);

					// NOTE: may be better to use switch for the various dataIdentifiers
					if (dataIdentifier == WriteSWFingerPrint) {
						// TODO Question does a test to see if in flash load mode need to be done
						if (securityAccess_isLocked(SA_LEVEL_MANUFACTURING_PRODUCTION) ) {
							// FlashLoader is locked
							// TODO negative response ConditionsNotCorrect 0x22
						} else {
							fl_message_t message;
							message.ID = FL_MESS_ADDRESS;
							message.payload.address.start_address =
									(((uint32_t)data[3]) << 24) | (((uint32_t)data[4]) << 16) | (((uint32_t)data[5]) << 8) | ((uint32_t)data[6]);
							UdsFlashProgramming_SendMessage(&message);
							PositiveResponseMessageWriteDataByIdentifier(dataIdentifier);
						}
					}

				}
				break;
			case RoutineControl:
				break;

				// end VANTEON ADDED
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

// VANTEON ADDED
void PositiveResponseMessageSecurityAccess(uint8_t SubFunction, uint16_t Seed)
{
	g_isotpPhySendBuf[0]= 0x67;
	g_isotpPhySendBuf[1]= SubFunction;
	// NOTE: seed is sent high byte first
	g_isotpPhySendBuf[2] = (uint8_t)((Seed & 0xFF00) >> 8) ;
	g_isotpPhySendBuf[3] = (uint8_t)((Seed & 0x00FF)) ;
	payload_size = 4;
	ret = isotp_send(&g_phylink, g_isotpPhySendBuf, payload_size);
}

void NegativeResponseMessageSecurityAccess(uint8_t SubFunction)
{
	g_isotpPhySendBuf[0]= 0x7F;
	g_isotpPhySendBuf[1]= SecurityAccess;
	if (SubFunction == SecurityAccessSendKeyProgrammingPPR) {
		g_isotpPhySendBuf[2]= InvalidKey;
	} else {
		g_isotpPhySendBuf[2]= SubFunctionNotSupported;
	}
	payload_size = 3;
	ret = isotp_send(&g_phylink, g_isotpPhySendBuf, payload_size);
}

void PositiveResponseMessageWriteDataByIdentifier( uint16_t dataIdentifier)
{
	g_isotpPhySendBuf[0]= 0x6E;
	// NOTE: dataIdentifier is sent high byte first
	g_isotpPhySendBuf[1] = (uint8_t)((dataIdentifier & 0xFF00) >> 8) ;
	g_isotpPhySendBuf[2] = (uint8_t)((dataIdentifier & 0x00FF)) ;
	payload_size = 3;
	ret = isotp_send(&g_phylink, g_isotpPhySendBuf, payload_size);
}

// END VANTEON ADDED
