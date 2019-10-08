/*
 * ECP_UDS.c
 *
 *  Created on: Jun 26, 2019
 *      Author: RBailey
 */

#include "string.h"
#include "FreeRTOS.h"
#include "S32K144_Functions.h"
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
#include "securityAccess.h"
#include "IMI_NM.h"
#include "ConfigSettings.h"
#include "semphr.h"
#include "pFlashStorage.h"
#include "utilities.h"
// VANTEON ADDED
#ifdef FLASHLOADER
#include "bootloaderSeedKey.h"
#include "UdsFlashProgramming.h"
#include "queue.h" //Used for testing Message Queues (Possibly useful for future Dev)
#endif
// end VANTEON ADDED
/*--Defines--*/

// Flash-1028: The Flashloader shall provide a diagnostic communication input buffer size of at least 4094 Byte.
#define PHYSICAL_BUFFER_SIZE 4096
#define FUNCTIONAL_BUFFER_SIZE 8

// time to wait before reset after reset request
// Should provide enough time for messages to get sent should be less than time out P2 (10761 figure 15.3-2)
#define RESET_WAIT pdMS_TO_TICKS(1000)

/* Function declarations */
void	UDS_parse (uint8_t *, uint16_t *);


/*--Global Variables--*/
/* Alloc IsoTpLink statically in RAM */
IsoTpLink g_phylink, g_funclink;
IsoTpLink g_C2BcastLink, g_C2P2C1Link, g_C2P2C2Link;

int	ret;
uint16_t payload_size, out_size, tempp;

/* manage buffer space locally and allow access to buffer pointer and size through access functions */
/* Allocate send and receive buffer statically in RAM */
static uint8_t isotpPhyRecvBuf[PHYSICAL_BUFFER_SIZE] __attribute__((section(".buffer_ram")));
static uint8_t isotpPhySendBuf[PHYSICAL_BUFFER_SIZE] __attribute__((section(".buffer_ram")));

/* currently functional addressing is not supported with multi-frame messages */
static uint8_t isotpFuncRecvBuf[FUNCTIONAL_BUFFER_SIZE] __attribute__((section(".buffer_ram")));
static uint8_t isotpFuncSendBuf[FUNCTIONAL_BUFFER_SIZE] __attribute__((section(".buffer_ram")));

/* CAN 2 link buffers */
static uint8_t isotpC2BcastSendBuf[2048] __attribute__((section(".buffer_ram")));
static uint8_t isotpC2Child1SendBuf[256] __attribute__((section(".buffer_ram")));
static uint8_t isotpC2Child2SendBuf[256] __attribute__((section(".buffer_ram")));
static uint8_t isotpC2Child1RecvBuf[256] __attribute__((section(".buffer_ram")));
static uint8_t isotpC2Child2RecvBuf[256] __attribute__((section(".buffer_ram")));

SemaphoreHandle_t xIsotpPhySendBufSemaphore = NULL;

//VANETON ADDED
#ifdef FLASHLOADER
//For testing purposes we are adding a test case here
//to test the UDS parse functions we have setup.
static QueueHandle_t UDS_message_queue = 0;

// variable for tracking Download/upload data transfers
static uint8_t  ExpectedTransferDataSequenceNumber = 0;
static uint8_t  LastTransferDataSequenceNumber = 0;
static uint8_t  SameSequenceNumberCounter = 0;

#endif
//END VANTEON ADDED

/*--Prototypes--*/
void PositiveResponseMessageDiagnosticSessionControl(uint8_t);
// VANTEON ADDED
void PositiveResponseMessageSecurityAccessWithSeed(uint8_t, uint16_t);
void PositiveResponseMessageBootloaderSecurityAccessWithSeed(uint8_t SubFunction, uint64_t Seed);
void PositiveResponseMessageWriteDataByIdentifier( uint16_t dataIdentifier);
void PositiveResponseMessageReadDataByIdentifier( uint16_t dataIdentifier, uint8_t *data, int dataSize);

void WriteDataByIdentifierWriteSWFingerPrint(  uint8_t * data, uint16_t * Msg_Size  );
void RoutineControlRoutineEraseMemory( uint8_t * data, uint16_t* Msg_Size  );
void RoutineControlRoutineCheckMemory( uint8_t * data,uint16_t* Msg_Size  );
void RoutineControlRoutineControlFailSafeReaction( uint8_t * data, uint16_t* Msg_Size  );
void RoutineControlRoutineCheckCompatibilityDependencies( uint8_t * data, uint16_t* Msg_Size  );
void PositiveResponseMessageDownloadRequest( uint8_t LengthFormat, uint32_t MaxBlockLength);
void PositiveResponseMessageTransferExit( void );
void PositiveResponseMessageSimple(uint8_t ServiceID, uint8_t SubFunction);
bool security_isAccessTypeRequestSeed(uint8_t accessType);
SecurityAccessTypes_t security_AccessToSecurityAccessType(uint8_t accessType);
void checkAndSendRestartMessage();
void ReadDataByIdentifierReadSoftwareFingerPrint( uint8_t * data, uint16_t * Msg_Size);
void ReadDataByIdentifierReadConfigurationFingerPrint( uint8_t * data, uint16_t * Msg_Size);
void WriteDataByIdentifierWriteConfigurationFingerPrint( uint8_t * data, uint16_t * Msg_Size );
bool isSystemLocked();
// END VANTEON ADDED
/*--CODE--*/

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
	} else if ( link == &g_C2BcastLink) {
		size = sizeof(isotpC2BcastSendBuf);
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
		xSemaphoreTake(xIsotpPhySendBufSemaphore,portMAX_DELAY);
		buf = isotpPhySendBuf;
	} else if (link == &g_funclink) {
		buf = isotpFuncSendBuf;
	} else if ( link == &g_C2BcastLink) {
		buf = isotpC2BcastSendBuf;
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
		xSemaphoreGive(xIsotpPhySendBufSemaphore);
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
	} else if ( link == &g_C2BcastLink) {
		// NOTE: broad cast is one way so same buffer can be used for send and receive
		size = sizeof(isotpC2BcastSendBuf);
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
	} else if (link == &g_C2BcastLink) {
		// NOTE: broad cast is one way so same buffer can be used for send and receive
		buf = isotpC2BcastSendBuf;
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

/* Initialize resources for UDS functions
 *
 * Function: UDS_init
 * Input: 	(none)
 * Return: 	none
 * Notes:
 */
int UDS_init()
{
	xIsotpPhySendBufSemaphore = xSemaphoreCreateMutex();
	if(xIsotpPhySendBufSemaphore == NULL)
	{
		return STATUS_EEE_ERROR_NO_ENOUGH_SPACE;
	}
	return STATUS_SUCCESS;
}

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

	//VANTEON ADDED
#ifdef FLASHLOADER
	// TODO: remove when test task is no longer needed
	//For testing purposes we are adding a test case here
	//to test the UDS parse functions we have setup.
	UDS_message_queue = xQueueCreate( 10, sizeof( void* ) );
	if( UDS_message_queue == 0 )
	{
		// Queue was not created and must not be used.
		while(1) {

		}
	}
#endif
	//END VANTEON ADDED

	/* Depending on what caused the processor to restart
	 * we may need to send a positive response.
	 */
	checkAndSendRestartMessage();


#ifndef FLASHLOADER
	//If in the application, Start the NM items. This sends a hello message
	IMI_NM_Init();
#endif

	for( ;; )
	{
		/* Poll link to handle multiple frame transmission */
		isotp_poll(&g_phylink);
		isotp_poll(&g_funclink);
		isotp_poll(&g_C2BcastLink);

		payload_size = UDS_GetIsotpLinkRecvBufSize(&g_phylink);
		ret = isotp_receive(&g_phylink, UDS_GetIsotpLinkRecvBuf(&g_phylink), payload_size, &out_size);
		if (ISOTP_RET_OK == ret) {
			UDS_parse(UDS_GetIsotpLinkRecvBuf(&g_phylink),&out_size);
			/* Handle physical addressing message */
		} else
		{
			payload_size = 8;
		}

		payload_size = UDS_GetIsotpLinkRecvBufSize(&g_funclink);
		ret = isotp_receive(&g_funclink, UDS_GetIsotpLinkRecvBuf(&g_funclink), payload_size, &out_size);
		if (ISOTP_RET_OK == ret) {
			/* Handle functional addressing message */
			UDS_parse(UDS_GetIsotpLinkRecvBuf(&g_funclink),&out_size);
		} else
		{
			payload_size = 0;
		}

		payload_size = UDS_GetIsotpLinkRecvBufSize(&g_C2BcastLink);
		ret = isotp_receive(&g_C2BcastLink, UDS_GetIsotpLinkRecvBuf(&g_C2BcastLink), payload_size, &out_size);
		if (ISOTP_RET_OK == ret) {
			/* Handle functional addressing message */
			UDS_parse(UDS_GetIsotpLinkRecvBuf(&g_C2BcastLink),&out_size);
		} else
		{
			payload_size = 0;
		}

		//VANTEON ADDED
#ifdef FLASHLOADER
		//For testing purposes we are adding a test case here
		//to test the UDS parse functions we have setup.
		UDS_message_t *testMessage;
		if(xQueueReceive(UDS_message_queue, &testMessage, 0 ) == pdTRUE)
		{
			UDS_parse(testMessage->data,&testMessage->size);
		}

#endif
		//END VANTEON ADDED
		//A value of zero allows another task to run, but will come back to this one the others are done.
		vTaskDelay(0);
	}
}

void	UDS_parse(uint8_t data[], uint16_t* Msg_Size )
{
	uint16_t	DataIdentifier,ServiceIdentifier;

	ServiceIdentifier = data[0];
	switch (ServiceIdentifier)
	{
	case DiagnosticSessionControl:
	{
		bool resetRequired = false;
		// TODO set resetRequired to be true when reset is needed
		// See 10761 figure 15.3-1 and 15.3-2
		switch (data[1])
		{
		case DefaultSessionPPR:
			UDSMode = DefaultSession;
			ConfigSettings_SetSessionControl(UDSMode);
			PositiveResponseMessageDiagnosticSessionControl(DefaultSessionPPR);
			break;
		case DefaultSessionNPPR:
			UDSMode = DefaultSession;
			ConfigSettings_SetSessionControl(UDSMode);
			break;
		case ProgrammingSessionPPR:
			UDSMode = ProgrammingSession;
			ConfigSettings_SetSessionControl(UDSMode);
			ConfigSettings_SetReasonForRestart(RestartReason_SessionControl_DefaultSession);
			NegativeResponseMessage(DiagnosticSessionControl, RequestCorrectRecievedResponsePending);
			resetRequired =true;
			break;
		case ProgrammingSessionNPPR:
			UDSMode = ProgrammingSession;
			ConfigSettings_SetSessionControl(UDSMode);
			resetRequired =true;
			break;
		case ExtendedDiagnosticSessionPPR:
			UDSMode = ExtendedDiagnosticSession;
			ConfigSettings_SetSessionControl(UDSMode);
			PositiveResponseMessageDiagnosticSessionControl(ExtendedDiagnosticSessionPPR);
			break;
		case ExtendedDiagnosticSessionNPPR:
			UDSMode = ExtendedDiagnosticSession;
			ConfigSettings_SetSessionControl(UDSMode);
			break;
		default:
			NegativeResponseMessage(DiagnosticSessionControl,SubFunctionNotSupported);
			break;
		} //End Switch data[1]

		if (resetRequired) {
			vTaskDelay ( RESET_WAIT );
			S32K144_SystemSoftwareReset();
		}
	}
	break;
	case EcuReset:
		switch (data[1])
		{
		case HardResetPPR:
			ConfigSettings_SetReasonForRestart(RestartReason_ECUReset_HardReset);
			NegativeResponseMessage(EcuReset, RequestCorrectRecievedResponsePending);
			vTaskDelay ( RESET_WAIT );
			S32K144_SystemSoftwareReset();

			break;
		case HardResetNPPR:
			// no response needed just reset
			vTaskDelay ( RESET_WAIT );
			S32K144_SystemSoftwareReset();
			break;
		default:
			NegativeResponseMessage(EcuReset,SubFunctionNotSupported);

		}
		break;
		case CommunicationControl:
			switch (data[1])
			{
			case EnableRxAndTxPPR:
				ComMode = EnableRxAndTx;
				PositiveResponseMessageSimple(0x68, EnableRxAndTxPPR);
				break;
			case EnableRxAndDisableTxPPR:
				ComMode = EnableRxAndDisableTx;
				PositiveResponseMessageSimple(0x68, EnableRxAndDisableTxPPR);
				break;
			case EnableRxAndTxNPPR:
				ComMode = EnableRxAndTx;
				break;
			case EnableRxAndDisableTxNPPR:
				ComMode = EnableRxAndDisableTx;
				break;
			default:
				NegativeResponseMessage(CommunicationControl,SubFunctionNotSupported);
				break;
			} //End Switch data[1]
			//break;
			case TesterPresent:
				switch (data[1])
				{
				case TesterPresentPPR:
					TesterPresentStat = true;
					PositiveResponseMessageSimple(0x7E, TesterPresentPPR);
					break;
				case TesterPresentNPPR:
					TesterPresentStat = true;
					break;
				default:
					NegativeResponseMessage(TesterPresent, SubFunctionNotSupported);
					break;
				} //End Switch data[1]
				break;
				case ControlDtcSetting:
					switch (data[1])
					{
					case ControlDTCSettingOnPPR:
						DTCSetting = On;
						PositiveResponseMessageSimple(0xC5, ControlDTCSettingOnPPR);
						break;
					case ControlDTCSettingOffPPR:
						DTCSetting = Off;
						PositiveResponseMessageSimple(0xC5, ControlDTCSettingOffPPR);
						break;
					case ControlDTCSettingOnNPPR:
						DTCSetting = On;
						break;
					case ControlDTCSettingOffNPPR:
						DTCSetting = Off;
						break;
					default:
						NegativeResponseMessage(ControlDtcSetting,SubFunctionNotSupported);
						break;
					} //End Switch data[1]
					break;
					// VANTEON ADDED
					case SecurityAccess:
					{
						uint8_t accessType = data[1];
						// Security Access sub-functions described in table found in 10746 section 11.2

						if(true == security_isAccessTypeRequestSeed(accessType))
						{
							SecurityAccessResponse_t outputResponse;
							uint16_t seed16 = 0xFFFF;
							uint64_t seed64 = 0xFFFFFFFFFFFFFFFF;
							SecurityAccessTypes_t securityTypeEnum = security_AccessToSecurityAccessType(accessType);
							if(securityTypeEnum == SA_ECU_FLASH_MEMORY_REPROGRAMMING_FOR_SLP9)
							{
#ifdef FLASHLOADER
								seed64 = BootloaderSeedKey_RequestSeed(&outputResponse);
#else
								outputResponse = SA_DENIED;
#endif
							}
							else
							{
								seed16 = securityAccess_RequestSeed(security_AccessToSecurityAccessType(accessType),&outputResponse);
							}
							switch(outputResponse)
							{
							case SA_SEED_GENERATED:
								if(securityTypeEnum == SA_ECU_FLASH_MEMORY_REPROGRAMMING_FOR_SLP9)
								{
									PositiveResponseMessageBootloaderSecurityAccessWithSeed(accessType, seed64);
								}
								else
								{
									PositiveResponseMessageSecurityAccessWithSeed(accessType, seed16);
								}
								break;
							case SA_TIME_DELAY_NOT_EXPIRED: 	NegativeResponseMessage(SecurityAccess,RequiredTimeDelayNotExpired); 	break;
							case SA_REQUEST_SEQUENCE_ERROR: 	NegativeResponseMessage(SecurityAccess,RequestSequenceError); 			break;
							case SA_DENIED:
								//This error will appear if the system is asked to generate a
								//seed for a not implemented/allowed security access.
								//UDS 677
								NegativeResponseMessage(SecurityAccess,SubFunctionNotSupported);
								break;
							default: NegativeResponseMessage(SecurityAccess,ConditionsNotCorrect); break;
							}
						}
						else
						{

							SecurityAccessTypes_t securityTypeEnum = security_AccessToSecurityAccessType(accessType);

							SecurityAccessResponse_t response;
							if(securityTypeEnum == SA_ECU_FLASH_MEMORY_REPROGRAMMING_FOR_SLP9)
							{
#ifdef FLASHLOADER
								if(*Msg_Size != 6)
								{
									NegativeResponseMessage(SecurityAccess,IncorrectMessageLengthOrInvalidFormat);
									break;
								}
								uint32_t key = (uint64_t)data[2]<<24 | (uint64_t)data[3]<<16 | (uint64_t)data[4]<<8 | (uint64_t)data[5];
								response = BootloaderSeedKey_SendKey(key);
#else
								response = SA_REQUEST_SEQUENCE_ERROR;
#endif
							}
							else
							{
								if(*Msg_Size != 4)
								{
									NegativeResponseMessage(SecurityAccess,IncorrectMessageLengthOrInvalidFormat);
									break;
								}
								uint16_t key = (uint16_t)data[2]<<8 | data[3];
								response = securityAccess_SendKey(securityTypeEnum, key);
							}
							switch(response)
							{
							case SA_POSITIVE_RESPONSE: 		PositiveResponseMessageSimple(0x67, accessType); 				break;
							case SA_INVALID_KEY: 			NegativeResponseMessage(SecurityAccess,InvalidKey); 			break;
							//case SA_INVALID_KEY: 			PositiveResponseMessageSimple(0x67, accessType); 				break;
							case SA_REQUEST_SEQUENCE_ERROR: NegativeResponseMessage(SecurityAccess,RequestSequenceError); 	break;
							default: 						NegativeResponseMessage(SecurityAccess,ConditionsNotCorrect); 	break;
							}
						}

						break;
					} //End CaseSecurityAccess
					case WriteDataByIdentifier:
					{
						DataIdentifier = ((uint16_t)data[1]) << 8 | ((uint16_t)data[2]);
						if(isSystemLocked())
						{
							NegativeResponseMessage(WriteDataByIdentifier,SecurityAccessDenied);
						}
						else
						{
							switch ( DataIdentifier )
							{
							case WriteSWFingerPrint: WriteDataByIdentifierWriteSWFingerPrint(data, Msg_Size); break;

							case WriteConfigurationFingerprint: WriteDataByIdentifierWriteConfigurationFingerPrint(data, Msg_Size); break;

							case AdjustBlockSizeandSTminParameter:
								// TODO: See FLASH 258 through 262 chapter 15 10761 Richard Question
								break;

							case VESPTable:
							{
								uint8_t solenoidMap[SOLENOID_MAP_SIZE];
								ConfigSettings_GetSolenoidMap(solenoidMap);

								memcpy (solenoidMap,&data[3],(size_t)(*Msg_Size-3));

								ConfigSettings_SetSolenoidMap(solenoidMap);

								for(uint32_t i = 0; i < TOT_NUM_SOLINOIDS; i++)
								{
									//for each in the VEPSING table check if this valve exists in the ECP
									valveCurrentStates[i].valveState = VALVE_UNKNOWN;
									valveCurrentStates[i].valveTransitionState = VALVE_IDLE;
									valveCurrentStates[i].controlName = solenoidMap[i];
								}
								PositiveResponseMessageWriteDataByIdentifier(DataIdentifier);
								break;
							}

							/*
							 * VIN code start here
							 */
							case VINCurrent:
							{
								uint8_t ECUDVer[VIN_SIZE]; //size of VIN
								ConfigSettings_SetVINOriginal(&data[3]);
								PositiveResponseMessageWriteDataByIdentifier(DataIdentifier);
								break;
							}

							case VINOdometerCounter:
							{
								uint8_t ECUDVer[4]; //size of VIN odometer
								ECUDVer[0] = 0;
								ECUDVer[1] = 0;
								ECUDVer[2] = 0;
								ECUDVer[3] = data[3];
								ConfigSettings_SetVINOdometerCounter(ECUDVer);
								PositiveResponseMessageWriteDataByIdentifier(DataIdentifier);
								break;
							}
							case VINOdometerCounterLimit:
							{
								uint8_t ECUDVer[4]; //size of VIN odometer
								ECUDVer[0] = 0;
								ECUDVer[1] = 0;
								ECUDVer[2] = 0;
								ECUDVer[3] = data[3];
								ConfigSettings_SetVINOdometerCounterLimit(ECUDVer);
								PositiveResponseMessageWriteDataByIdentifier(DataIdentifier);
								break;
							}

							default:
								NegativeResponseMessage(WriteDataByIdentifier,RequestOutOfRange);
								break;
							} //End Switch DataIdentifier
						}
						break;
					} //End Case WriteDataByIdentifier
					case ReadDataByIdentifier:
					{
						uint16_t DataIdentifier;
						DataIdentifier = ((uint16_t)data[1]) << 8 | ((uint16_t)data[2]);
						if(isSystemLocked())
						{
							NegativeResponseMessage(ReadDataByIdentifier,SecurityAccessDenied);
						}
						else
						{
							switch(DataIdentifier)
							{
							case ReprogrammingAttemptCounter:
							{
								uint8_t buf[4];
								uint16_t attempts = ConfigSettings_GetReprogrammingAttemptCounter();
								buf[0] = (attempts >> 8) & 0xFF;
								buf[1] = (attempts >> 0) & 0xFF;
								buf[2] = (MAX_REPROGRAM_ATTEMPT >> 8) & 0xFF;
								buf[2] = (MAX_REPROGRAM_ATTEMPT >> 0) & 0xFF;
								PositiveResponseMessageReadDataByIdentifier(DataIdentifier, buf, 4);
							}
							case NumberOfAvailableDiscreteValueBytes:
							{
								uint8_t ECUDiscrete[1];
								ECUDiscrete[0] = 0;
								PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUDiscrete, 1);
								break;
							}
							case NumberOfAvailableAnalogValues:
							{
								uint8_t ECUAnalog[1];
								ECUAnalog[0] = 0;
								PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUAnalog, 1);
								break;
							}
							case ActiveDiagnosticInformation:
							{
								uint8_t ECUDSI[4];
								ECUDSI[0] = utillities_Get_StatusOfECU_states();
								ECUDSI[1] = 0x00;
								ECUDSI[2] = 0x00;
								ECUDSI[2] = ConfigSettings_GetSessionControl();
								PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUDSI, 4);
								break;
							}
							case FreightlinerECUIdentificationHWPartNumber:
							{
								//0004480078001
								uint8_t ECUDSI[13] = {'0','0','0','4','4','8','0','0','7','8','0','0','1'};
								PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUDSI, 13);
								break;
							}
							case FreightlinerECUIdentificationSWPartNumber:
							{
								uint8_t ECUDSI[13] = {'0', '6', '-', '9', '6', '3', '6', '3', '-', '0', '0', '0', ' '};
								PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUDSI, 13);
								break;
							}
							case HardwareVersionInformation:
							{
								HardwareVersion_t hardwareVersion;
								ConfigSettings_GetHardwareVersion(&hardwareVersion);
								uint8_t HWdata[3];
								memcpy(&HWdata, &hardwareVersion, 3);
								PositiveResponseMessageReadDataByIdentifier(DataIdentifier, HWdata, 3);
								break;
							}
							case SoftwareVersionInformation:
							{
								uint8_t SWdata[3];
								SoftwareVersion_t softwareVersion;
								pFlashStorage_getApplicationSoftwareVersion(&softwareVersion);
								memcpy(SWdata,&softwareVersion,3);
								PositiveResponseMessageReadDataByIdentifier(DataIdentifier, SWdata, 3);
								break;
							}
							case BootSoftwareVersionInformation:
							{
								uint8_t SWdata[3];
								SoftwareVersion_t softwareVersion;
								pFlashStorage_getBootLoaderSoftwareVersion(&softwareVersion);
								memcpy(SWdata,&softwareVersion,3);
								PositiveResponseMessageReadDataByIdentifier(DataIdentifier, SWdata, 3);
								break;
							}
							case ECUModelType:
							{
								uint8_t ECUModel[1];
								ECUModel[0] = ECUModel_NUMBER;
								PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUModel, 1);
								break;
							}
							case ECUSerialNumber:
							{
								uint8_t ECUSN[10];
								ECUSN[0] = 1;
								ECUSN[1] = 0;
								ECUSN[2] = 0x0f;
								ECUSN[3] = 0x0e;
								ECUSN[4] = 0x0e;
								ECUSN[5] = 0x0b;
								ECUSN[6] = 0x0d;
								ECUSN[7] = 0x0a;
								ECUSN[8] = 0x0e;
								ECUSN[9] = 0x0d;
								PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUSN, 10);
								break;
							}
							case SystemSupplierECUHardwarePartNumber:
							{
								uint8_t ECUSN[10];
								ECUSN[0] = 2;
								ECUSN[1] = 0;
								ECUSN[2] = 0x0f;
								ECUSN[3] = 0x0e;
								ECUSN[4] = 0x0e;
								ECUSN[5] = 0x0b;
								ECUSN[6] = 0x0d;
								ECUSN[7] = 0x0a;
								ECUSN[8] = 0x0e;
								ECUSN[9] = 0x0d;
								PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUSN, 10);
								break;
							}
							case SystemSupplierECUHardwareVersionNumber:
							{
								uint8_t ECUSN[10];
								ECUSN[0] = 3;
								ECUSN[1] = 0;
								ECUSN[2] = 0x0f;
								ECUSN[3] = 0x0e;
								ECUSN[4] = 0x0e;
								ECUSN[5] = 0x0b;
								ECUSN[6] = 0x0d;
								ECUSN[7] = 0x0a;
								ECUSN[8] = 0x0e;
								ECUSN[9] = 0x0d;
								PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUSN, 10);
								break;
							}
							case SystemSupplierECUSoftwarePartNumber:
							{
								uint8_t ECUSN[10];
								ECUSN[0] = 4;
								ECUSN[1] = 0;
								ECUSN[2] = 0x0f;
								ECUSN[3] = 0x0e;
								ECUSN[4] = 0x0e;
								ECUSN[5] = 0x0b;
								ECUSN[6] = 0x0d;
								ECUSN[7] = 0x0a;
								ECUSN[8] = 0x0e;
								ECUSN[9] = 0x0d;
								PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUSN, 10);
								break;
							}
							case SystemSupplierECUSoftwareVersionNumber:
							{
								uint8_t ECUSN[10];
								ECUSN[0] = 5;
								ECUSN[1] = 0;
								ECUSN[2] = 0x0f;
								ECUSN[3] = 0x0e;
								ECUSN[4] = 0x0e;
								ECUSN[5] = 0x0b;
								ECUSN[6] = 0x0d;
								ECUSN[7] = 0x0a;
								ECUSN[8] = 0x0e;
								ECUSN[9] = 0x0d;
								PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUSN, 10);
								break;
							}
							case DiagnosticSpecificationInformation:
							{
								uint8_t ECUDSI[3];
								ECUDSI[0] = 0x0d;	//MBN 10747 2013-02
								ECUDSI[1] = 0x6d;	//MBN 10761 2013-02
								ECUDSI[2] = 0xbf;	//MBN 10746-2 2013-04 (Truck)
								PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUDSI, 3);
								break;
							}
							case DiagnosticSpecificationVersionInformationStandardizedDiagnosticData:
							{
								uint8_t ECUDVer[2];
								ECUDVer[0] = 0x0;	//A001 002 30 99 release 2.8
								ECUDVer[1] = 0x1b;	//
								PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUDVer, 2);
								break;
							}
							case HardwareSupplierIdentification:
							{
								uint8_t ECUDVer[2];	//Supplier code 0x0102 is assigned to IMI: email 8/7
								ECUDVer[0] = 0x01;
								ECUDVer[1] = 0x02;
								PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUDVer, 2);
								break;
							}
							case SoftwareSupplierIdentification:
							{
								uint8_t ECUDVer[2]; //Supplier code 0x0102 is assigned to IMI: email 8/7
								ECUDVer[0] = 0x01;
								ECUDVer[1] = 0x02;
								PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUDVer, 2);
								break;
							}
							/*
							 * VIN code start here
							 */
							case VINOriginal:
							{
								uint8_t ECUDVer[VIN_SIZE]; //size of VIN
								ConfigSettings_GetVINOriginal(ECUDVer);
								PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUDVer, VIN_SIZE);
								break;
							}
							case VINCurrent:
							{
								uint8_t ECUDVer[VIN_SIZE]; //size of VIN
								ConfigSettings_GetVINCurrent(ECUDVer);
								PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUDVer, VIN_SIZE);
								break;
							}
							case VINOdometerCounter:
							{
								uint8_t ECUDVer[1]; //size of VIN odometer
								ECUDVer[0] = ConfigSettings_GetVINOdometerCounter();
								PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUDVer, 1);
								break;
							}
							case VINOdometerCounterLimit:
							{
								uint8_t ECUDVer[1]; //size of VIN odometer
								ECUDVer[0] = (uint8_t) ConfigSettings_GetVINOdometerCounterLimit();
								PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUDVer, 1);
								break;
							}
							case ReadSoftwareFingerprint:
								ReadDataByIdentifierReadSoftwareFingerPrint( data, Msg_Size );
								break;
							case ReadConfigurationFingerprint:
							{
								ReadDataByIdentifierReadConfigurationFingerPrint( data, Msg_Size );
							}
							break;
							default:
								NegativeResponseMessage(ReadDataByIdentifier,RequestOutOfRange);
								break;
							}
						}
					}
					break;
					case RoutineControl:
					{
						uint16_t RoutineIdentifier;
						RoutineIdentifier = (((uint32_t)data[2]) << 8) | ((uint32_t)data[3]);
						if(isSystemLocked())
						{
							NegativeResponseMessage(RoutineControl,SecurityAccessDenied);
						}
						else
						{
							switch (RoutineIdentifier)
							{
							case RoutineEraseMemory: RoutineControlRoutineEraseMemory(data, Msg_Size); break;
							/* note: RoutineCheckMemory and RoutineCheckRoutine use same process */
							case RoutineCheckMemory: RoutineControlRoutineCheckMemory(data, Msg_Size); break;
							case RoutineCheckRoutine: RoutineControlRoutineCheckMemory(data, Msg_Size); break;
							case RoutineControlFailSafeReaction: RoutineControlRoutineControlFailSafeReaction(data, Msg_Size); break;
							case RoutineCheckCompatibilityDependencies: RoutineControlRoutineCheckCompatibilityDependencies(data, Msg_Size); break;
							case RoutineControlLimpHome: break; //TODO: I cannot find documentation for this command, however it is sent with data[1] == 0x81 so it needs no Positive Response
							default:   NegativeResponseMessage(RoutineControl,RequestOutOfRange); break;
							}
						}
					}
					break;
					case RequestDownload:
#ifdef FLASHLOADER
						/* Request download Record definition
						 * See 10747 tables 85 and 87 section 8.13
						 * data[0]   - Request Download
						 * data[1]   - Data format identifier
						 * data[2]   - Address and Length Format Identifier
						 * data[3-n] - Memory Address
						 * data[(n+1) - k]   - Memory Size
						 */
					{
						uint8_t DataFormatIdentifier = data[1];
						uint8_t MemoryAddressSize = data[2] & 0x0F;
						uint8_t MemoryDataSize = (data[2] & 0xF0) >> 4;
						uint8_t DataIndex;
						uint32_t MemoryAddess = 0;
						uint32_t MemorySize = 0;
						uint8_t ExpectedMessageSize = 3 + MemoryAddressSize + MemoryDataSize;

						if ( ExpectedMessageSize != *Msg_Size) {
							// Invalid message size UDS 934
							NegativeResponseMessage(RequestDownload, IncorrectMessageLengthOrInvalidFormat);
							break;
						}

						if (UdsFlashProgramming_DownloadActive()) {
							// Download in progress UDS 935
							NegativeResponseMessage(RequestDownload, ConditionsNotCorrect);
							break;
						}

						// if data format is not 0x00 ( no compression, no encryption ) send negative response
						if (DataFormatIdentifier != 0x00) {
							// unsupported Data format Identifier UDS 936
							NegativeResponseMessage(RequestDownload, RequestOutOfRange);
							break;
						}

						if (BootloaderSeedKey_isLocked() ) {
							// FlashLoader is locked UDS 937
							NegativeResponseMessage(RequestDownload, SecurityAccessDenied);
							break;
						}

						// Parse memory address and size
						DataIndex = 3;
						for ( int i = 0; i < MemoryAddressSize; i++ ) {
							MemoryAddess = MemoryAddess << 8;
							MemoryAddess = MemoryAddess | data[DataIndex++];
						}
						for ( int i = 0; i < MemoryDataSize; i++ ) {
							MemorySize = MemorySize << 8;
							MemorySize = MemorySize | data[DataIndex++];
						}

						if ( (MemoryAddess % 8) != 0u) {
							// invalid address, Must be multiple of 8
							// use UDS 938 and return 0x70 Not accepted
							NegativeResponseMessage(RequestDownload, UploadDownloadNotAccepted);
							break;
						}

						fl_message_t message;
						message.ID = FL_MESS_REQUEST_DOWNLOAD;
						message.payload.reqDownload.start_address = MemoryAddess;
						message.payload.reqDownload.size = MemorySize;
						message.payload.reqDownload.format = DataFormatIdentifier;
						if (UdsFlashProgramming_SendMessage(&message) == STATUS_SUCCESS) {
							// MaxBlockLength is the MAX length of the TransferData message that can be received
							// MaxBlockLength the size of the whole message including header and data
							// Format identifier is 0xn0 where n = number bytes used for MaxBlockLength
							// Format Identifier 0x20 indicates 2 bytes for MaxBlockLength, NOTE: tester doens't seem to like more than 2 bytes
							PositiveResponseMessageDownloadRequest((uint8_t)0x20, (uint32_t)UDS_GetIsotpLinkSendBufSize( &g_phylink));
							// ExpectedTransferDataSequenceNumber starts at 1  UDS 978, uDS 979
							ExpectedTransferDataSequenceNumber = 1;
							SameSequenceNumberCounter = 0;
							LastTransferDataSequenceNumber = 0;
						} else {
							// Unable to handle request UDS 938
							NegativeResponseMessage(RequestDownload, UploadDownloadNotAccepted);
						}
					}
#else
					NegativeResponseMessage(RequestDownload, ServiceNotSupportedInActiveSession);
#endif
					break; // end case RequestDownload

					case TransferData:
#ifdef FLASHLOADER
					{

						/* Transfer Data Record definition
						 * See 10747 tables 93 and 94 section 8.15
						 * data[0]   - TransferData
						 * data[1]   - SequenceNumber
						 * data[2-n] - data
						 */
						uint8_t SequenceNumber = data[1];

						if(isSystemLocked())
						{
							NegativeResponseMessage(TransferData,SecurityAccessDenied);
						}
						else
						{
							if (  *Msg_Size > (uint32_t)UDS_GetIsotpLinkSendBufSize( &g_phylink)) {
								// Invalid message size UDS 1010, FLASH 152
								NegativeResponseMessage(TransferData, IncorrectMessageLengthOrInvalidFormat);
								break;
							}

							// Note: UDS 1011 is for both download and upload, only download is implemented.
							if (!UdsFlashProgramming_DownloadActive()) {
								// no Download Request in progress UDS 1011
								NegativeResponseMessage(TransferData, ConditionsNotCorrect);
								break;
							}

							if (( SequenceNumber != LastTransferDataSequenceNumber) && (SequenceNumber != ExpectedTransferDataSequenceNumber))  {
								// Invalid sequence number UDS 983, 1015
								NegativeResponseMessage(TransferData, WrongBlockSequenceNumber);
								break;
							}

							if ( SequenceNumber == LastTransferDataSequenceNumber) {
								// same sequence number UDS 983, 984
								SameSequenceNumberCounter++;
								if (SameSequenceNumberCounter > 5 ) {
									// send suspended
									NegativeResponseMessage(TransferData, TransferDataSuspended);
									// Send abort to flash task to abort transfer
									fl_message_t message;
									message.ID = FL_MESS_ABORT;
									UdsFlashProgramming_SendMessage(&message);

								} else {
									// send positive response
									PositiveResponseMessageTransferData(SequenceNumber, NULL , 0);
								}
							}

							if ( SequenceNumber == ExpectedTransferDataSequenceNumber) {
								// process data block UDS 985
								data_buffer_t * dataBuffer = NULL;
								if ((dataBuffer = UdsFlashProgramming_GetBufferFromPool()) != NULL) {
									dataBuffer->data_size = *Msg_Size - 2;
									if (dataBuffer->data_size > dataBuffer->buffer_size) {
										/* There may be a better error handling than just trimming data
										 * But the message size is check above so there shouldn't be buffer overrun here
										 * This check is just a sanity check before actual copy.
										 * If the data is actually trimmed then the CRC will fail protecting the process.
										 */
										dataBuffer->data_size = dataBuffer->buffer_size;
									}
									fl_message_t message;
									message.ID = FL_MESS_TRANSFER_DATA;
									message.payload.data.data_buffer = dataBuffer;
									message.payload.data.sequenceNumber = SequenceNumber;
									memcpy(dataBuffer->data, &data[2],dataBuffer->data_size);
									if (UdsFlashProgramming_SendMessage(&message) == STATUS_SUCCESS ) {
										// Sequence number wrap to 0 from 0xFF
										if ( ExpectedTransferDataSequenceNumber == 0xFF) {
											ExpectedTransferDataSequenceNumber = 0;
										} else {
											ExpectedTransferDataSequenceNumber = SequenceNumber + 1;
										}
										LastTransferDataSequenceNumber = SequenceNumber;
										SameSequenceNumberCounter = 0;
										// Debug for testing at DTNA
										NegativeResponseMessage(TransferData, RequestCorrectRecievedResponsePending);
									} else {
										// Unable to post message UDS 1013
										NegativeResponseMessage(TransferData, BusyRepeatRequest);
										UdsFlashProgramming_ReturnBufferToPool(dataBuffer);
									}
								} else {
									// Unable get data buffer UDS 1013
									// NOTE: with one buffer in the pool this is also the case where the previous transfer is not complete
									NegativeResponseMessage(TransferData, BusyRepeatRequest);
								}
							}
						}
					}

#else
					NegativeResponseMessage(RequestDownload, ServiceNotSupportedInActiveSession);
#endif
					break; // end case TransferData
					case RequestTransferExit:
#ifdef FLASHLOADER
					{
						if ( *Msg_Size != 1) {
							// Invalid message size UDS 1037
							NegativeResponseMessage(RequestTransferExit, IncorrectMessageLengthOrInvalidFormat);
							break;
						}

						if (!UdsFlashProgramming_DownloadComplete()) {
							// Invalid message size UDS 1038
							NegativeResponseMessage(RequestTransferExit, RequestSequenceError);
							break;
						}

						if (!UdsFlashProgramming_DownloadActive()) {
							// Invalid message size UDS 1040
							NegativeResponseMessage(RequestTransferExit, RequestSequenceError);
							break;
						}
						if (BootloaderSeedKey_isLocked())
						{
							NegativeResponseMessage(RequestTransferExit, SecurityAccessDenied);
						}

						fl_message_t message;
						message.ID = FL_MESS_TRANSFER_EXIT;
						if (UdsFlashProgramming_SendMessage(&message) == STATUS_SUCCESS) {
							PositiveResponseMessageTransferExit( );
						} else {
							// Unable to post message UDS 1036
							NegativeResponseMessage(RequestTransferExit, BusyRepeatRequest);
						}
					}
#else
					NegativeResponseMessage(RequestTransferExit, ServiceNotSupportedInActiveSession);
#endif
					break; // end case RequestTransferExit

					// end VANTEON ADDED
					default:
						NegativeResponseMessage(TesterPresent,SubFunctionNotSupported);
						break;
	}
}

void WriteDataByIdentifierWriteSWFingerPrint( uint8_t * data, uint16_t * Msg_Size )
{
	/* Write Data by Identifier SW FingerPrint Record definition
	 * See 10747 table 75 and A0010023099 Table 29 section 5.2.16
	 * data[0]    - Write data by identifier
	 * data[1-2]  - Data Identifier
	 * data[3-22] - FingerPrint
	 */


	uint16_t dataIdentifier;

	dataIdentifier = ((uint16_t)data[1]) << 8 | ((uint16_t)data[2]);
#ifdef FLASHLOADER

	if (BootloaderSeedKey_isLocked())
	{
		// FlashLoader is locked
		NegativeResponseMessage(WriteDataByIdentifier,SecurityAccessDenied);
	}
	else
	{
		//if Msg_Size != WriteDataByIdentifier(1) + Data Identifier(2) + Finger Print (9)
		if(*Msg_Size ==  (1 + 2 + sizeof(FingerPrint_t)))
		{
			fl_message_t message;
			message.ID = FL_MESS_WRITE_FINGERPRINT;
			memcpy(message.payload.writeFingerPrint.fingerPrint, &data[3],sizeof(FingerPrint_t));
			if (UdsFlashProgramming_SendMessage(&message) == STATUS_SUCCESS) {
				PositiveResponseMessageWriteDataByIdentifier(dataIdentifier);
			} else {
				// couldn't queue message
				NegativeResponseMessage(RoutineControl,BusyRepeatRequest);
			}
		}
		//TODO: Monaco is not running REV D and Later, and is sending the
		//Logical block with its Finger Print. They need to fix this.
		else if(*Msg_Size ==  (1 + 2 + 1 + sizeof(FingerPrint_t)))
		{
			fl_message_t message;
			message.ID = FL_MESS_WRITE_FINGERPRINT;
			memcpy(message.payload.writeFingerPrint.fingerPrint, &data[4],sizeof(FingerPrint_t));
			if (UdsFlashProgramming_SendMessage(&message) == STATUS_SUCCESS) {
				PositiveResponseMessageWriteDataByIdentifier(dataIdentifier);
			} else {
				// couldn't queue message
				NegativeResponseMessage(RoutineControl,BusyRepeatRequest);
			}
		}
		else
		{
			NegativeResponseMessage(WriteDataByIdentifier,IncorrectMessageLengthOrInvalidFormat);
		}
	}
#else
	// Application handling goes here
#endif
}

void WriteDataByIdentifierWriteConfigurationFingerPrint( uint8_t * data, uint16_t * Msg_Size )
{
	/* Write Data by Identifier Configrutation FingerPrint Record definition
	 * See A0010023099 Table 29 section 5.2.18
	 * data[0]    - Write data by identifier
	 * data[1-2]  - Data Identifier
	 * data[3]    - Configuration Block # (should be 0)
	 * data[4-13] - FingerPrint
	 */
	uint16_t dataIdentifier;

	dataIdentifier = ((uint16_t)data[1]) << 8 | ((uint16_t)data[2]);
	if (securityAccess_isLocked(SA_LEVEL_ENGINEERING_DEVELOPMENT))
	{
		// FlashLoader is locked
		NegativeResponseMessage(WriteDataByIdentifier,SecurityAccessDenied);
	}
	else
	{
		//if Msg_Size != WriteDataByIdentifier(1) + Data Identifier(2) + Block #(1) + Finger Print (9)
		if(*Msg_Size ==  (1 + 2 + 1 + sizeof(FingerPrint_t)))
		{
			ConfigSettings_SetConfigFingerPrint(&data[4]);
			PositiveResponseMessageWriteDataByIdentifier(dataIdentifier);
		}
		else
		{
			NegativeResponseMessage(WriteDataByIdentifier,IncorrectMessageLengthOrInvalidFormat);
		}
	}
}

void ReadDataByIdentifierReadSoftwareFingerPrint( uint8_t * data, uint16_t * Msg_Size )
{
	uint16_t dataIdentifier;
	dataIdentifier = ((uint16_t)data[1]) << 8 | ((uint16_t)data[2]);

	int size = sizeof(LogicalBlockStatus_t) * NUMBER_OF_LOGICAL_BLOCKS;
	uint8_t buffer[size];
	ConfigSettings_GetFingerPrints(buffer);
	PositiveResponseMessageReadDataByIdentifier(dataIdentifier, buffer, size);
}

void ReadDataByIdentifierReadConfigurationFingerPrint( uint8_t * data, uint16_t * Msg_Size )
{
	uint16_t dataIdentifier;
	dataIdentifier = ((uint16_t)data[1]) << 8 | ((uint16_t)data[2]);

	int size = sizeof(FingerPrint_t);
	uint8_t buffer[size];
	ConfigSettings_SetConfigFingerPrint(buffer);
	PositiveResponseMessageReadDataByIdentifier(dataIdentifier, buffer, size);
}


void RoutineControlRoutineEraseMemory( uint8_t * data, uint16_t* Msg_Size  )
{
	/* Routine Control Erase Memory Record definition
	 * See 10747 table 82 section 8.12 and A0010023099 Table 65 section 6.2
	 * data[0]   - Routine Control
	 * data[1]   - subfunction
	 * data[2-3] - RoutineIdentifier
	 * Rev D and later contain the following
	 * data[4]   - addressFormatIdentifier (always 0x01)
	 * data[5]   - MemoryAddressIndex
	 */

#ifdef FLASHLOADER
	uint8_t subFunction = data[1];

	// handle Rev C
	if (*Msg_Size == 4 ) {
		data[4] = 0x1;	/*addressFormatIdentifier (always 0x01) */
		data[5] = 0x0;	/* assume Logical Block 0 */
		*Msg_Size = 6;
	}
	//UDS 848: If the length of the request message is incorrect the ECU shall respond with the negative response code [13 hex] - Incorrect Message Length / Invalid Format.
	if (*Msg_Size != 6) {
		NegativeResponseMessage(RoutineControl, IncorrectMessageLengthOrInvalidFormat);
		return;
	}

	if (BootloaderSeedKey_isLocked() ) {
		// FlashLoader is locked
		NegativeResponseMessage(RoutineControl,SecurityAccessDenied);
		return;
	}

	// FLASH 132 - Subfunctions StopRoutine and RequestRoutineResult not supported
	// Table 10.1-1 only lists StartRoutinePPR, StartRoutineNPPR is treated as StartRoutinePPR
	if ((subFunction != StartRoutinePPR) && (subFunction != StartRoutineNPPR)) {
		NegativeResponseMessage(RoutineControl,SubFunctionNotSupported);
	}

	fl_message_t message;
	message.ID = FL_MESS_ERASE;
	message.payload.erase.index = data[5];
	message.payload.erase.surpressPPR = false;  // always send positive response
	if (UdsFlashProgramming_SendMessage(&message) == STATUS_SUCCESS) {
		//  Negative Response with pending positive response
		NegativeResponseMessage(RoutineControl,RequestCorrectRecievedResponsePending);
	} else {
		// couldn't queue message
		NegativeResponseMessage(RoutineControl,BusyRepeatRequest);
	}
#else
	// FLASH-137 serviceNotSupportedInActiceSession ECU is not in
	// a) BootMode – ExtendedDiagnosticSession or
	// b) BootMode – ProgrammingSession
	NegativeResponseMessage(RoutineControl,ServiceNotSupportedInActiveSession);

#endif
}
void RoutineControlRoutineCheckMemory( uint8_t * data, uint16_t* Msg_Size  )
{
	/* Routine Control Check Memory Record definition
	 * See 10747 table 82 section 8.12 and A0010023099 Table 76 section 6.2
	 * data[0]     - Routine Control
	 * data[1]     - subfunction
	 * data[2-3]   - RoutineIdentifier
	 * data[4-5]   - number of CRC bytes (always 4)
	 * data[6-9]   - CRC value (high byte first)
	 * data[10-11] - number of Signature bytes ( 128 for Class CCC )
	 * data[12-n]  - signature
	 *
	 * Above shows both CRC present, message may contain neither, both or either one.
	 * If both CRC is first
	 * CRC is always 4 bytes
	 * If just Signature Signature number of bytes starts at data[4]
	 * Signature is either 20 bytes for Security class C or 128 bytes for Security Class CCC
	 */

#ifdef FLASHLOADER
	uint8_t subFunction = data[1];
	uint16_t routineIdentifier = ((uint16_t)data[2]) << 8 | ((uint16_t)data[3]);
	uint16_t numSignatureBytes = 0;
	uint8_t * pSignature = NULL;
	uint16_t numCrcBytes = 0;
	uint8_t * pCRC = NULL;
	uint16_t computedMsgSize = 4;  /* min Size is 4 bytes CRC and signature may not be there */

	/*
	 * Check to see if there is a CRC
	 */
	if (*Msg_Size > computedMsgSize) {
		/* if CRC data[4] and data[5] should be value 4 */
		numCrcBytes = ((uint16_t)data[4]) << 8 | ((uint16_t)data[5]);
		if (numCrcBytes == 4) {
			/* CRC is present */
			computedMsgSize += 2 + numCrcBytes;
			pCRC = &data[6];

		} else {
			/* extra data is a signature not CRC */
			numCrcBytes = 0;
		}
	}
	/*
	 * Check for presence of Signature.
	 */
	if (*Msg_Size > computedMsgSize ) {
		numSignatureBytes = ((uint16_t)data[computedMsgSize]) << 8 | ((uint16_t)data[computedMsgSize+1]);
		pSignature = &data[computedMsgSize+2];
		computedMsgSize += 2 + numSignatureBytes;
	}

	//UDS 848: If the length of the request message is incorrect the ECU shall respond with the negative response code [13 hex] - Incorrect Message Length / Invalid Format.
	// Basic check memory + 2 for size of CRC + 2 for size of sig. + numCrcBytes + numSignatureBytes
	if (*Msg_Size != computedMsgSize) {
		NegativeResponseMessage(RoutineControl, IncorrectMessageLengthOrInvalidFormat);
		return;
	}
	// FLASH 132 - Subfunctions StopRoutine and RequestRoutineResult not supported
	// Table 10.1-1 only lists StartRoutinePPR,  StartRoutineNPPR is treated as a StartRoutinePPR
	if ((subFunction != StartRoutinePPR) && (subFunction != StartRoutineNPPR)) {
		NegativeResponseMessage(RoutineControl,SubFunctionNotSupported);
	}

	//  FLASH 140 - No valid security access sequence was executed in the past. Security access is not granted.
	if (BootloaderSeedKey_isLocked() ) {
		NegativeResponseMessage(RoutineControl,SecurityAccessDenied);
		return;
	}

	// FLASH - 140  sequenceError - No diagnostic service request “RequestTransferExit” was received in the past.
	if (UdsFlashProgramming_DownloadActive()) {
		NegativeResponseMessage(RoutineControl, RequestSequenceError);
	}

	fl_message_t message;
	message.ID = FL_MESS_CHECK;
	message.payload.checkMemory.routineIdentifier = routineIdentifier;
	message.payload.checkMemory.numCrcBytes = numCrcBytes;
	if (( numCrcBytes > 0 ) && (pCRC != NULL)) {
		memcpy(message.payload.checkMemory.CrcBytes, pCRC, numCrcBytes);
	}
	message.payload.checkMemory.numSignatureBytes = numSignatureBytes;
	if ((numSignatureBytes > 0 ) && (pSignature != NULL)) {
		memcpy(message.payload.checkMemory.signatureBytes, pSignature, numSignatureBytes);
	}
	if (UdsFlashProgramming_SendMessage(&message) == STATUS_SUCCESS) {
		//  Negative Response with pending positive response
		NegativeResponseMessage(RoutineControl,RequestCorrectRecievedResponsePending);
	} else {
		// couldn't queue message
		NegativeResponseMessage(RoutineControl,BusyRepeatRequest);
	}
#else
	// FLASH-140 serviceNotSupportedInActiceSession ECU is not in
	// a) BootMode – ExtendedDiagnosticSession or
	// b) BootMode – ProgrammingSession
	NegativeResponseMessage(RoutineControl,ServiceNotSupportedInActiveSession);

#endif


}
void RoutineControlRoutineControlFailSafeReaction( uint8_t * data, uint16_t* Msg_Size  )
{
	// TODO: need to implement both start and stop with and without PPR (see table 10.1-1 in 10761)
	// Richard question ??

}
void RoutineControlRoutineCheckCompatibilityDependencies( uint8_t * data, uint16_t* Msg_Size  )
{

	/* Routine Control Check Compatibility Record definition
	 * See 10747 table 82 section 8.12 and A0010023099 section 6.2.7
	 * data[0]   - Routine Control
	 * data[1]   - subfunction
	 * data[2-3] - RoutineIdentifier
	 */

#ifdef FLASHLOADER
	uint8_t subFunction = data[1];

	//UDS 848: If the length of the request message is incorrect the ECU shall respond with the negative response code [13 hex] - Incorrect Message Length / Invalid Format.
	if (*Msg_Size != 4) {
		NegativeResponseMessage(RequestDownload, IncorrectMessageLengthOrInvalidFormat);
		return;
	}

	// FLASH 132 - Subfunctions StopRoutine and RequestRoutineResult not supported
	// Table 10.1-1 only lists StartRoutinePPR,  StartRoutineNPPR is treated as StartRoutinePPR
	if ((subFunction != StartRoutinePPR) && (subFunction != StartRoutineNPPR)) {
		NegativeResponseMessage(RoutineControl,SubFunctionNotSupported);
	}

	//  FLASH 143 - No valid security access sequence was executed in the past. Security access is not granted.
	if (BootloaderSeedKey_isLocked() ) {
		NegativeResponseMessage(RoutineControl,SecurityAccessDenied);
		return;
	}

	// FLASH - 143  sequenceError - No diagnostic service request RoutineControl – Start Routine – CheckMemory" was received in the past..
	if (UdsFlashProgramming_MemoryCheckComplete()) {
		NegativeResponseMessage(RoutineControl, RequestSequenceError);
	}

	fl_message_t message;
	message.ID = FL_MESS_COMPATIBILITY;
	if (UdsFlashProgramming_SendMessage(&message) == STATUS_SUCCESS) {
		//  Negative Response with pending positive response
		NegativeResponseMessage(RoutineControl,RequestCorrectRecievedResponsePending);
	} else {
		// couldn't queue message
		NegativeResponseMessage(RoutineControl,BusyRepeatRequest);
	}
#else
	// FLASH-140 serviceNotSupportedInActiceSession ECU is not in
	// a) BootMode – ExtendedDiagnosticSession or
	// b) BootMode – ProgrammingSession
	NegativeResponseMessage(RoutineControl,ServiceNotSupportedInActiveSession);

#endif
}

void PositiveResponseMessageDiagnosticSessionControl(uint8_t SubFunction)
{
	uint8_t *buf = UDS_GetIsotpLinkSendBuf( &g_phylink);
	buf[0]= 0x50;
	buf[1]= SubFunction;
	buf[2]= 0;
	buf[3]= 50;  // 50 mSec (lsb = 1mSec)
	buf[4]= 0;
	buf[5]= 100; // 1000 mSec (lsb = 10mSec)
	payload_size = 6;
	ret = isotp_send(&g_phylink, buf, payload_size);
	UDS_ReturnIsotpLinkSendBuf( &g_phylink);
}

// VANTEON ADDED
void PositiveResponseMessageSecurityAccessWithSeed(uint8_t SubFunction, uint16_t Seed)
{
	uint8_t *buf = UDS_GetIsotpLinkSendBuf( &g_phylink);
	buf[0]= 0x67;
	buf[1]= SubFunction;
	// NOTE: seed is sent high byte first
	buf[2] = (uint8_t)((Seed & 0xFF00) >> 8) ;
	buf[3] = (uint8_t)((Seed & 0x00FF)) ;
	payload_size = 4;
	ret = isotp_send(&g_phylink, buf, payload_size);
	UDS_ReturnIsotpLinkSendBuf( &g_phylink);
}

void PositiveResponseMessageBootloaderSecurityAccessWithSeed(uint8_t SubFunction, uint64_t Seed)
{
	uint8_t *buf = UDS_GetIsotpLinkSendBuf( &g_phylink);
	buf[0]= 0x67;
	buf[1]= SubFunction;
	// NOTE: seed is sent high byte first
	buf[2] = (uint8_t)((Seed & 0xFF00000000000000) >> 56);
	buf[3] = (uint8_t)((Seed & 0x00FF000000000000) >> 48);
	buf[4] = (uint8_t)((Seed & 0x0000FF0000000000) >> 40);
	buf[5] = (uint8_t)((Seed & 0x000000FF00000000) >> 32);
	buf[6] = (uint8_t)((Seed & 0x00000000FF000000) >> 24);
	buf[7] = (uint8_t)((Seed & 0x0000000000FF0000) >> 16);
	buf[8] = (uint8_t)((Seed & 0x000000000000FF00) >>  8);
	buf[9] = (uint8_t)((Seed & 0x00000000000000FF) >>  0);
	payload_size = 10;
	ret = isotp_send(&g_phylink, buf, payload_size);
	UDS_ReturnIsotpLinkSendBuf( &g_phylink);
}

void PositiveResponseMessageWriteDataByIdentifier( uint16_t dataIdentifier)
{
	uint8_t *buf = UDS_GetIsotpLinkSendBuf( &g_phylink);
	// requirements UDS 795, UDS 798
	buf[0]= 0x6E;
	// NOTE: dataIdentifier is sent high byte first
	buf[1] = (uint8_t)((dataIdentifier & 0xFF00) >> 8) ;
	buf[2] = (uint8_t)((dataIdentifier & 0x00FF)) ;
	payload_size = 3;
	ret = isotp_send(&g_phylink, buf, payload_size);
	UDS_ReturnIsotpLinkSendBuf( &g_phylink);
}

void PositiveResponseMessageReadDataByIdentifier( uint16_t dataIdentifier, uint8_t* data, int dataSize)
{
	uint8_t *buf = UDS_GetIsotpLinkSendBuf( &g_phylink);
	// requirements UDS 579
	buf[0]= 0x62;
	// NOTE: dataIdentifier is sent high byte first
	buf[1] = (uint8_t)((dataIdentifier & 0xFF00) >> 8) ;
	buf[2] = (uint8_t)((dataIdentifier & 0x00FF)) ;

	// Perform some error checking around dataSize
	if ((dataSize + 2) > UDS_GetIsotpLinkSendBufSize( &g_phylink)) {
		dataSize = UDS_GetIsotpLinkSendBufSize( &g_phylink) - 2;
	}
	memcpy(&buf[3],data,dataSize);
	payload_size = 3 + dataSize;
	ret = isotp_send(&g_phylink, buf, payload_size);
	UDS_ReturnIsotpLinkSendBuf( &g_phylink);
}

void PositiveResponseMessageRoutineControl( uint8_t subFunction, uint16_t routineIdentifier, uint8_t * status, uint8_t statusLen)
{
	uint8_t *buf = UDS_GetIsotpLinkSendBuf( &g_phylink);
	// requirements UDS 1452, UDS 887, UDS 888,
	buf[0]= 0x71;
	buf[1]= subFunction;
	// NOTE: routineIdentifier is sent high byte first
	buf[2] = (uint8_t)((routineIdentifier & 0xFF00) >> 8) ;
	buf[3] = (uint8_t)((routineIdentifier & 0x00FF)) ;
	payload_size = 4;
	if (status != NULL) {
		if (statusLen > (UDS_GetIsotpLinkSendBufSize( &g_phylink)-payload_size)) {
			// status too big trim
			statusLen = UDS_GetIsotpLinkSendBufSize( &g_phylink)-payload_size;
		}
		for (int i=0; i < statusLen; i++){
			buf[payload_size++] = status[i];
		}
	}
	ret = isotp_send(&g_phylink, buf, payload_size);
	UDS_ReturnIsotpLinkSendBuf( &g_phylink);
}

void PositiveResponseMessageDownloadRequest( uint8_t LengthFormat, uint32_t MaxBlockLength)
{
	uint8_t MaxBlockLengthSize = LengthFormat >> 4;
	uint8_t shift;

	uint8_t *buf = UDS_GetIsotpLinkSendBuf( &g_phylink);

	/* it seems tester like to keep it below 4090 */
	if (MaxBlockLength > 4090) {
		MaxBlockLength = 4090;
	}

	// requirements UDS 926, 929,
	// table 86 in 10747 defines LengthFromat
	buf[0]= 0x74;
	buf[1]= LengthFormat;
	// Store MaxBlockLength MSB first
	shift = 8*(MaxBlockLengthSize - 1);
	payload_size = 2;
	for (int i = 0; i < MaxBlockLengthSize; i++) {
		buf[payload_size++] = (uint8_t)((MaxBlockLength >> shift) & 0xFF);
		shift -= 8;
	}
	ret = isotp_send(&g_phylink, buf, payload_size);
	UDS_ReturnIsotpLinkSendBuf( &g_phylink);
}

void PositiveResponseMessageTransferData( uint8_t SequenceNumber, uint8_t * data, uint32_t DataLen)
{
	uint8_t *buf = UDS_GetIsotpLinkSendBuf( &g_phylink);
	// requirements UDS 998, 1004
	buf[0]= 0x76;
	buf[1]= SequenceNumber;
	payload_size = 2;
	// upload data
	if ((data != NULL) && (DataLen != 0)) {
		if (DataLen > (sizeof(buf)-payload_size)) {
			// Data too big trim
			DataLen = sizeof(buf)-payload_size;
		}
		for (int i = 0; i < DataLen; i++) {
			buf[payload_size++] = data[i];
		}
	}
	ret = isotp_send(&g_phylink, buf, payload_size);
	UDS_ReturnIsotpLinkSendBuf( &g_phylink);
}
void PositiveResponseMessageTransferExit( void )
{
	uint8_t *buf = UDS_GetIsotpLinkSendBuf( &g_phylink);
	// requirements UDS 1029
	buf[0]= 0x77;
	payload_size = 1;
	ret = isotp_send(&g_phylink, buf, payload_size);
	UDS_ReturnIsotpLinkSendBuf( &g_phylink);
}


void NegativeResponseMessage( uint8_t SubFunction, uint8_t ResponseCode)
{
	uint8_t *buf = UDS_GetIsotpLinkSendBuf( &g_phylink);
	buf[0]= 0x7F;
	buf[1]= SubFunction;
	buf[2]= ResponseCode;
	payload_size = 3;
	ret = isotp_send(&g_phylink, buf, payload_size);
	UDS_ReturnIsotpLinkSendBuf( &g_phylink);
}

void PositiveResponseMessageSimple(uint8_t ServiceID, uint8_t SubFunction)
{
	uint8_t *buf = UDS_GetIsotpLinkSendBuf( &g_phylink);
	buf[0]= ServiceID;
	buf[1]= SubFunction;
	payload_size = 2;
	ret = isotp_send(&g_phylink, buf, payload_size);
	UDS_ReturnIsotpLinkSendBuf( &g_phylink);
}

#ifdef FLASHLOADER
//For testing purposes we are adding a test case here
//to test the UDS parse functions we have setup.

/* API call to send message to ECP_UDS task
 *
 * Function: UDS_SendMessage
 * Input: 	message - message to send
 * Return: 	0 if success, 1 if message couldn't be set
 * Notes: 	The message is copied upon success
 */
int UDS_SendMessage(UDS_message_t* message)
{
	int ret_val = 1; // assume failure

	if(UDS_message_queue != 0) {
		if (xQueueSend( UDS_message_queue, &message, 0 ) == pdTRUE) {
			ret_val = 0;
			vTaskDelay(0); // let ECP_UDS task read the message
		}
	}
	return ret_val;
}
#endif

bool security_isAccessTypeRequestSeed(uint8_t accessType)
{
	if(accessType%2 == 1)
	{
		return true;
	}
	return false;
}

SecurityAccessTypes_t security_AccessToSecurityAccessType(uint8_t accessType)
{
	SecurityAccessTypes_t type = SA_NOT_APPLICABLE;

	if(accessType == 1 || accessType == 2)
	{
		type = SA_PROTECTED_ENGINEERING_ACCESS;
	}
	else if(accessType == 3 || accessType == 4)
	{
		type = SA_ANTI_THEFT_ECU_INITALIZATION;
	}
	else if(accessType == 5 || accessType == 6)
	{
		type = SA_ECU_FLASH_MEMORY_REPROGRAMMING_FOR_SLP9;
	}
	else if(accessType == 7 || accessType == 8)
	{
		type = SA_SPECIAL_VEHICLE_ASSEMBLY_PLANT_FUNCTIONS;
	}
	else if(accessType == 9 || accessType == 0xA)
	{
		type = SA_SPECIAL_FUNCTIONS;
	}
	else if(accessType == 0xB || accessType == 0xC)
	{
		type = SA_ONLINE_SEED_AND_KEY_PROCESS;
	}
	else if(accessType == 0x11 || accessType == 0x12)
	{
		type = SA_ECU_FLASH_MEMORY_REPROGRAMMING;
	}
	else if(accessType == 0x5F || accessType == 0x60)
	{
		type = SA_END_OF_LIFE_ACTIVATION_OF_PYROTECHNIC_DEVICES;
	}

	return type;
}

void checkAndSendRestartMessage()
{
	switch(ConfigSettings_GetReasonForRestart())
	{
	//case RestartReason_ClearReason:
	case RestartReason_None:
		break;
	case RestartReason_ECUReset_HardReset:
		PositiveResponseMessageSimple(0x51, HardResetPPR);
		ConfigSettings_SetReasonForRestart(RestartReason_ClearReason);
		break;
	case RestartReason_SessionControl_DefaultSession:
		PositiveResponseMessageDiagnosticSessionControl(ProgrammingSessionPPR);
		ConfigSettings_SetReasonForRestart(RestartReason_ClearReason);
		break;
	default:
		ConfigSettings_SetReasonForRestart(RestartReason_ClearReason);
		break;
	}
}

/**
 * This should not be used for bootloader specific functions. This should
 * only be used to check if we are allowed to read/write identifiers and
 * other trivial items.
 *
 * BECASUE: the security for the flashloader is more complex than the
 * normal security, so we need to make sure flashloading is still protected
 * by ONLY the flashloader access.
 */
bool isSystemLocked()
{
#ifdef FLASHLOADER
	return (BootloaderSeedKey_isLocked() && securityAccess_isLocked(SA_LEVEL_ENGINEERING_DEVELOPMENT));
#else
	return securityAccess_isLocked(SA_LEVEL_ENGINEERING_DEVELOPMENT);
#endif
}
// END VANTEON ADDED
