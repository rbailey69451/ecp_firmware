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
#include "EEPROM.h"
#include "ECP_UDS.h"
// VANTEON ADDED
#ifdef FLASHLOADER
#include "UdsFlashProgramming.h"
// TODO: Should Security be in shared code ??
#include "securityAccess.h"
#include "queue.h" //Used for testing Message Queues (Possibly useful for future Dev)
#endif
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

//VANETON ADDED
#ifdef FLASHLOADER
//For testing purposes we are adding a test case here
//to test the UDS parse functions we have setup.
static QueueHandle_t UDS_message_queue = 0;
static UDS_message_t messageIn;

// variable for tracking Download/upload data transfers
static uint32_t transferDataMaxSize = 0;
static uint8_t  ExpectedTransferDataSequenceNumber = 0;
static uint8_t  LastTransferDataSequenceNumber = 0;
static uint8_t  SameSequenceNumberCounter = 0;

#endif
//END VANTEON ADDED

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
void PositiveResponseMessageSecurityAccess(uint8_t);
void PositiveResponseMessageSecurityAccessWithSeed(uint8_t, uint16_t);
void NegativeResponseMessageSecurityAccess(uint8_t);
void PositiveResponseMessageWriteDataByIdentifier( uint16_t dataIdentifier);
void NegativeResponseMessageWriteDataByIdentifier( uint8_t SubFunction);
void PositiveResponseMessageReadDataByIdentifier( uint16_t dataIdentifier, uint8_t *data, int dataSize);
void NegativeResponseMessageReadDataByIdentifier( uint8_t SubFunction);
void PositiveResponseMessageRoutineControl( uint8_t SubFunction, uint16_t RoutineIdentifier, uint8_t * status, uint8_t statusLen);
void NegativeResponseMessageRoutineControl( uint8_t responseCode);

void WriteDataByIdentifierWriteSWFingerPrint(  uint8_t * data  );
void RoutineControlRoutineEraseMemory( uint8_t * data );
void RoutineControlRoutineCheckMemory( uint8_t * data );
void RoutineControlRoutineControlFailSafeReaction( uint8_t * data );
void RoutineControlRoutineCheckCompatibilityDependencies( uint8_t * data );
void PositiveResponseMessageDownloadRequest( uint8_t LengthFormat, uint32_t MaxBlockLength);
void NegativeResponseMessageGeneric( uint8_t SubFunction, uint8_t ResponseCode);
void PositiveResponseMessageTransferData( uint8_t SequenceNumber, uint8_t * data, uint32_t DataSize);
void PositiveResponseMessageTransferExit( void );
// END VANTEON ADDED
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

	//VANTEON ADDED
#ifdef FLASHLOADER
	//For testing purposes we are adding a test case here
	//to test the UDS parse functions we have setup.
	UDS_message_queue = xQueueCreate( 10, sizeof( UDS_message_t ) );
	if( UDS_message_queue == 0 )
	{
		// Queue was not created and must not be used.
		// TODO: add error handling
		while(1) {

		}
	}
#endif
	//END VANTEON ADDED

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

//VANTEON ADDED
#ifdef FLASHLOADER
		//For testing purposes we are adding a test case here
		//to test the UDS parse functions we have setup.
		if(xQueueReceive(UDS_message_queue, &messageIn, 0 ) == pdTRUE)
		{
			UDS_parse(messageIn.data,&messageIn.size);
		}

#endif
//END VANTEON ADDED
	}
}


void	UDS_parse(uint8_t data[], uint16_t* Msg_Size )
{
	uint16_t	DataIdentifier,ServiceIdentifier;

	ServiceIdentifier = data[0];
	switch (ServiceIdentifier)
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
			} //End Switch data[1]
			break;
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
			} //End Switch data[1]
			break;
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
			} //End Switch data[1]
			break;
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
			} //End Switch data[1]
			break;
		// VANTEON ADDED
		case SecurityAccess:
		{
			uint8_t accessType = data[1];
			// Security Access sub-functions described in table found in 10746 section 11.2
			switch (accessType)
			{
				// TODO QUestion does a test to see if in flash load mode need to be done, or compile time code?
				/* May want to consider calling security functions i.e SecurityAccessFlashProgramming(data)
				 * and let each function test the Security sub-function with each function returning 1 if handled or 0 if not.
				 * If handled the function would be responsible for sending the appropriate positive or negative response
				 */
				case SecurityAccessRequestSeedProgrammingPPR:
				{
					// Requirements: UDS-646
#ifdef FLASHLOADER
					SecurityAccessResponse_t outputResponse;
					uint16_t seed = securityAccess_RequestSeed(SA_ECU_FLASH_MEMORY_REPROGRAMMING,&outputResponse);

					switch(outputResponse)
					{
						case SA_SEED_GENERATED:
							PositiveResponseMessageSecurityAccessWithSeed(accessType, seed);
							break;
						case SA_TIME_DELAY_NOT_EXPIRED:
							NegativeResponseMessageSecurityAccess(RequiredTimeDelayNotExpired);
							break;
						case SA_DENIED:
							//This error will appear if the system is asked to generate a
							//seed for a not implemented/allowed security access.
							//UDS 677
							NegativeResponseMessageSecurityAccess(SubFunctionNotSupported);
							break;
						case SA_REQUEST_SEQUENCE_ERROR:
							NegativeResponseMessageSecurityAccess(RequestSequenceError);
							break;
						default:
							NegativeResponseMessageSecurityAccess(ConditionsNotCorrect);
							break;
					}
#else
					// TODO: make sure correct response code is sent
					NegativeResponseMessageSecurityAccess(SubFunctionNotSupported);
#endif
					break;
				}
				case SecurityAccessSendKeyProgrammingPPR:
				{
					// Requirements UDS-648
#ifdef FLASHLOADER
					if(*Msg_Size != 4)
					{
						NegativeResponseMessageSecurityAccess(IncorrectMessageLengthOrInvalidFormat);
						break;
					}
					uint16_t key = data[2]<<8 | data[3];
					SecurityAccessResponse_t response;
					response = securityAccess_SendKey(SA_ECU_FLASH_MEMORY_REPROGRAMMING, key);

					switch(response)
					{
					case SA_POSITIVE_RESPONSE: 		PositiveResponseMessageSecurityAccess(accessType); 				break;
					case SA_INVALID_KEY: 			NegativeResponseMessageSecurityAccess(InvalidKey); 				break;
					case SA_REQUEST_SEQUENCE_ERROR: NegativeResponseMessageSecurityAccess(RequestSequenceError); 	break;
					default: 						NegativeResponseMessageSecurityAccess(ConditionsNotCorrect); 	break;
					}

#else
					// TODO: make sure correct response code is sent
					NegativeResponseMessageSecurityAccess(SubFunctionNotSupported);
#endif
					break;
				}
				default:
					//UDS 677
					NegativeResponseMessageSecurityAccess(SubFunctionNotSupported);
					break;
			} //End Switch
			break;
		} //End CaseSecurityAccess
		case WriteDataByIdentifier:
		{
			DataIdentifier = ((uint16_t)data[1]) << 8 | ((uint16_t)data[2]);

			switch ( DataIdentifier )
			{
				case WriteSWFingerPrint: WriteDataByIdentifierWriteSWFingerPrint(data); break;

				case VESPTable:
				{
					uint8_t solenoidMap[SOLENOID_MAP_SIZE];
					EEPROM_GetSolenoidMap(solenoidMap);

					memcpy (solenoidMap,&data[3],(size_t)(*Msg_Size-3));

					EEPROM_SetSolenoidMap(solenoidMap);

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
				default:
					NegativeResponseMessageWriteDataByIdentifier(RequestOutOfRange);
					break;
			} //End Switch DataIdentifier
			break;
		} //End Case WriteDataByIdentifier
		case ReadDataByIdentifier:
			{
				uint16_t DataIdentifier;
				DataIdentifier = ((uint16_t)data[1]) << 8 | ((uint16_t)data[2]);
				switch(DataIdentifier)
				{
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
					case HardwareVersionInformation:
					{
						uint8_t HWdata[3];
						HWdata[0] = HWYEAR;
						HWdata[1] = HWWEEK;
						HWdata[2] = HWPATCH;
						PositiveResponseMessageReadDataByIdentifier(DataIdentifier, HWdata, 3);
						break;
					}
					case SoftwareVersionInformation:
					{
						uint8_t SWdata[3];
						SWdata[0] = SWYEAR;
						SWdata[1] = SWWEEK;
						SWdata[2] = SWPATCH;
						PositiveResponseMessageReadDataByIdentifier(DataIdentifier, SWdata, 3);
						break;
					}
					case BootSoftwareVersionInformation:
					{
						uint8_t SWdata[3];
						SWdata[0] = SWYEAR;
						SWdata[1] = SWWEEK;
						SWdata[2] = SWPATCH;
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
						uint8_t ECUDVer[2];
						ECUDVer[0] = 0xA5;	//IMI supplier TODO update
						ECUDVer[1] = 0x1b;	//
						PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUDVer, 2);
						break;
					}
					case SoftwareSupplierIdentification:
					{
						uint8_t ECUDVer[2];
						ECUDVer[0] = 0xA5;	//IMI supplier TODO update
						ECUDVer[1] = 0x1b;	//
						PositiveResponseMessageReadDataByIdentifier(DataIdentifier, ECUDVer, 2);
						break;
					}
					default:
						NegativeResponseMessageWriteDataByIdentifier(RequestOutOfRange);
						break;
				}
			}
			break;
		case RoutineControl:
			{
				uint16_t RoutineIdentifier;
				RoutineIdentifier = (((uint32_t)data[2]) << 8) | ((uint32_t)data[3]);
				switch (RoutineIdentifier)
				{
				case RoutineEraseMemory: RoutineControlRoutineEraseMemory(data); break;
				case RoutineCheckMemory: RoutineControlRoutineCheckMemory(data); break;
				case RoutineControlFailSafeReaction: RoutineControlRoutineControlFailSafeReaction(data); break;
				case RoutineCheckCompatibilityDependencies: RoutineControlRoutineCheckCompatibilityDependencies(data);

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
					NegativeResponseMessageGeneric(RequestDownload, IncorrectMessageLengthOrInvalidFormat);
					break;
				}

				if (UdsFlashProgramming_DownloadActive()) {
					// Download in progress UDS 935
					NegativeResponseMessageGeneric(RequestDownload, ConditionsNotCorrect);
					break;
				}

				// if data format is not 0x00 ( no compression, no encryption ) send negative response
				if (DataFormatIdentifier != 0x00) {
					// unsupported Data format Identifier UDS 936
					NegativeResponseMessageGeneric(RequestDownload, RequestOutOfRange);
					break;
				}

				if (securityAccess_isLocked(SA_LEVEL_MANUFACTURING_PRODUCTION) ) {
					// FlashLoader is locked UDS 937
					NegativeResponseMessageGeneric(RequestDownload, SecurityAccessDenied);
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

				fl_message_t message;
				message.ID = FL_MESS_REQUEST_DOWNLOAD;
				message.payload.reqDownload.start_address = MemoryAddess;
				message.payload.reqDownload.size = MemorySize;
				message.payload.reqDownload.format = DataFormatIdentifier;
				if (UdsFlashProgramming_SendMessage(&message) ) {
					// MaxBlockLength is the MAX length of the TransferData message that can be received
					// MaxBlockLength the size of the whole message including header and data
					// Format identifier is 0xn0 where n = number bytes used for MaxBlockLength
					// TODO: Question what is the max?? Need something better than hard coded numbers
					transferDataMaxSize = (uint32_t)512;
					PositiveResponseMessageDownloadRequest((uint8_t)0x40, transferDataMaxSize);
					// ExpectedTransferDataSequenceNumber starts at 1  UDS 978, uDS 979
					ExpectedTransferDataSequenceNumber = 1;
					SameSequenceNumberCounter = 0;
					LastTransferDataSequenceNumber = 0;
				} else {
					// Unable to handle request UDS 938
					NegativeResponseMessageGeneric(RequestDownload, UploadDownloadNotAccepted);
				}
			}
#else
			NegativeResponseMessageGeneric(RequestDownload, ServiceNotSupportedInActiveSession);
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

			if (  *Msg_Size > transferDataMaxSize) {
				// Invalid message size UDS 1010, FLASH 152
				NegativeResponseMessageGeneric(TransferData, IncorrectMessageLengthOrInvalidFormat);
				break;
			}

			// TODO: UDS 1011 is for both download and upload, only download is implemented
			if (!UdsFlashProgramming_DownloadActive()) {
				// no Download Request in progress UDS 1011
				NegativeResponseMessageGeneric(TransferData, ConditionsNotCorrect);
				break;
			}

			if (( SequenceNumber != LastTransferDataSequenceNumber) && (SequenceNumber != ExpectedTransferDataSequenceNumber))  {
				// Invalid sequence number UDS 983, 1015
				NegativeResponseMessageGeneric(TransferData, WrongBlockSequenceNumber);
				break;
			}

			if ( SequenceNumber == LastTransferDataSequenceNumber) {
				// same sequence number UDS 983, 984
				SameSequenceNumberCounter++;
				if (SameSequenceNumberCounter > 5 ) {
					// send suspended
					NegativeResponseMessageGeneric(TransferData, TransferDataSuspended);
					// TODO: any thing else Needed here?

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
						// TODO: better error handling than just trimming data
						dataBuffer->data_size = dataBuffer->buffer_size;
					}
					fl_message_t message;
					message.ID = FL_MESS_TRANSFER_DATA;
					message.payload.data.data_buffer = dataBuffer;
					if (UdsFlashProgramming_SendMessage(&message) ) {
						// Sequence number wrap to 0 from 0xFF
						if ( ExpectedTransferDataSequenceNumber == 0xFF) {
							ExpectedTransferDataSequenceNumber = 0;
						} else {
							ExpectedTransferDataSequenceNumber = SequenceNumber + 1;
						}
						LastTransferDataSequenceNumber = SequenceNumber;
						SameSequenceNumberCounter = 0;
						NegativeResponseMessageGeneric(TransferData, RequestCorrectRecievedResponsePending);
					} else {
						// Unable to post message UDS 1013
						NegativeResponseMessageGeneric(TransferData, BusyRepeatRequest);
					}
				} else {
					// Unable get data buffer UDS 1013
					NegativeResponseMessageGeneric(TransferData, BusyRepeatRequest);
				}
			}
		}

#else
			NegativeResponseMessageGeneric(RequestDownload, ServiceNotSupportedInActiveSession);
#endif
			break; // end case TransferData
		case RequestTransferExit:
#ifdef FLASHLOADER
		{
			if ( *Msg_Size != 1) {
				// Invalid message size UDS 1037
				NegativeResponseMessageGeneric(RequestTransferExit, IncorrectMessageLengthOrInvalidFormat);
				break;
			}

			if (!UdsFlashProgramming_DownloadComplete()) {
				// Invalid message size UDS 1038
				NegativeResponseMessageGeneric(RequestTransferExit, RequestSequenceError);
				break;
			}

			if (!UdsFlashProgramming_DownloadActive()) {
				// Invalid message size UDS 1040
				NegativeResponseMessageGeneric(RequestTransferExit, RequestSequenceError);
				break;
			}

			fl_message_t message;
			message.ID = FL_MESS_TRANSFER_EXIT;
			if (UdsFlashProgramming_SendMessage(&message) ) {
				PositiveResponseMessageTransferExit( );
			} else {
				// Unable to post message UDS 1036
				NegativeResponseMessageGeneric(RequestTransferExit, BusyRepeatRequest);
			}
		}
#else
			NegativeResponseMessageGeneric(RequestTransferExit, ServiceNotSupportedInActiveSession);
#endif
			break; // end case RequestTransferExit

			// end VANTEON ADDED
		default:
			NegativeResponseMessageTesterPresent(SubFunctionNotSupported);
			break;
	}
}

void WriteDataByIdentifierWriteSWFingerPrint( uint8_t * data )
{

	uint16_t dataIdentifier;

	dataIdentifier = ((uint16_t)data[2]) << 8 | ((uint16_t)data[3]);
	// TODO Security is 0x11 for Flashloader
#ifdef FLASHLOADER
	if (securityAccess_isLocked(SA_LEVEL_MANUFACTURING_PRODUCTION) ) {
		// FlashLoader is locked
		NegativeResponseMessageWriteDataByIdentifier(SecurityAccessDenied);
	} else {

		// TODO: this may not be correct
		fl_message_t message;
		message.ID = FL_MESS_REQUEST_DOWNLOAD;
		message.payload.reqDownload.start_address =
				(((uint32_t)data[3]) << 24) | (((uint32_t)data[4]) << 16) | (((uint32_t)data[5]) << 8) | ((uint32_t)data[6]);
		UdsFlashProgramming_SendMessage(&message);
		PositiveResponseMessageWriteDataByIdentifier(dataIdentifier);
	}
#else
	// Application handling goes here
#endif
}

void RoutineControlRoutineEraseMemory( uint8_t * data )
{
	/* Routine Control Erase Memory Record definition
	 * See 10747 table 82 section 8.12 and A0010023099 Table 65 section 6.2
	 * data[0]   - Routine Control
	 * data[1]   - subfunction
	 * data[2-3] - RoutineIdentifier
	 * data[4]   - addressFormatIdentifier (always 0x01)
	 * data[5]   - MemoryAddressIndex
	 */
	uint8_t subFunction = data[1];

#ifdef FLASHLOADER
	if (securityAccess_isLocked(SA_LEVEL_MANUFACTURING_PRODUCTION) ) {
		// FlashLoader is locked
		NegativeResponseMessageRoutineControl(SecurityAccessDenied);
	} else {

		if ((subFunction == StartRoutinePPR) || (subFunction == StartRoutineNPPR)) {
			fl_message_t message;
			message.ID = FL_MESS_ERASE;
			message.payload.erase.index = data[5];
			message.payload.erase.surpressPPR = (subFunction == StartRoutineNPPR);
			if (UdsFlashProgramming_SendMessage(&message) ) {
				//  Negative Response with pending positive response
				// TODO: Question should this negative response be suppressed if StartRoutineNPPR?
				NegativeResponseMessageRoutineControl(RequestCorrectRecievedResponsePending);
			} else {
				// couldn't queue message
				NegativeResponseMessageRoutineControl(BusyRepeatRequest);
			}
		}
	}
#else
	//TODO: Is this the correct response -- JASH
	// updated to ServiceNotSupportedInActiveSession which should be the correct response - JOTT
	NegativeResponseMessageRoutineControl(ServiceNotSupportedInActiveSession);

#endif
}
void RoutineControlRoutineCheckMemory( uint8_t * data )
{

}
void RoutineControlRoutineControlFailSafeReaction( uint8_t * data )
{

}
void RoutineControlRoutineCheckCompatibilityDependencies( uint8_t * data )
{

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
void PositiveResponseMessageSecurityAccess(uint8_t SubFunction)
{
	g_isotpPhySendBuf[0]= 0x67;
	g_isotpPhySendBuf[1]= SubFunction;
	payload_size = 2;
	ret = isotp_send(&g_phylink, g_isotpPhySendBuf, payload_size);
}

void PositiveResponseMessageSecurityAccessWithSeed(uint8_t SubFunction, uint16_t Seed)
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
	g_isotpPhySendBuf[2]= SubFunction;
	payload_size = 3;
	ret = isotp_send(&g_phylink, g_isotpPhySendBuf, payload_size);
}

void PositiveResponseMessageWriteDataByIdentifier( uint16_t dataIdentifier)
{
	// requirements UDS 795, UDS 798
	g_isotpPhySendBuf[0]= 0x6E;
	// NOTE: dataIdentifier is sent high byte first
	g_isotpPhySendBuf[1] = (uint8_t)((dataIdentifier & 0xFF00) >> 8) ;
	g_isotpPhySendBuf[2] = (uint8_t)((dataIdentifier & 0x00FF)) ;
	payload_size = 3;
	ret = isotp_send(&g_phylink, g_isotpPhySendBuf, payload_size);
}

void NegativeResponseMessageWriteDataByIdentifier( uint8_t SubFunction)
{
	// requirements UDS 799
	g_isotpPhySendBuf[0]= 0x7F;
	g_isotpPhySendBuf[1]= WriteDataByIdentifier;
	g_isotpPhySendBuf[2]= SubFunction;
	payload_size = 3;
	ret = isotp_send(&g_phylink, g_isotpPhySendBuf, payload_size);
}

void PositiveResponseMessageReadDataByIdentifier( uint16_t dataIdentifier, uint8_t* data, int dataSize)
{
	// requirements UDS 579
	g_isotpPhySendBuf[0]= 0x62;
	// NOTE: dataIdentifier is sent high byte first
	g_isotpPhySendBuf[1] = (uint8_t)((dataIdentifier & 0xFF00) >> 8) ;
	g_isotpPhySendBuf[2] = (uint8_t)((dataIdentifier & 0x00FF)) ;

	//TODO: Perform some error checking around dataSize
	memcpy(&g_isotpPhySendBuf[3],data,dataSize);
	payload_size = 3 + dataSize;
	ret = isotp_send(&g_phylink, g_isotpPhySendBuf, payload_size);
}

void NegativeResponseMessageReadDataByIdentifier( uint8_t SubFunction)
{
	// requirements UDS 799
	g_isotpPhySendBuf[0]= 0x7F;
	g_isotpPhySendBuf[1]= ReadDataByIdentifier;
	g_isotpPhySendBuf[2]= SubFunction;
	payload_size = 3;
	ret = isotp_send(&g_phylink, g_isotpPhySendBuf, payload_size);
}

void PositiveResponseMessageRoutineControl( uint8_t subFunction, uint16_t routineIdentifier, uint8_t * status, uint8_t statusLen)
{
	// requirements UDS 1452, UDS 887, UDS 888,
	g_isotpPhySendBuf[0]= 0x71;
	g_isotpPhySendBuf[1]= subFunction;
	// NOTE: routineIdentifier is sent high byte first
	g_isotpPhySendBuf[2] = (uint8_t)((routineIdentifier & 0xFF00) >> 8) ;
	g_isotpPhySendBuf[3] = (uint8_t)((routineIdentifier & 0x00FF)) ;
	payload_size = 4;
	if (status != NULL) {
		if (statusLen > (sizeof(g_isotpPhySendBuf)-payload_size)) {
			// status too big trim
			statusLen = sizeof(g_isotpPhySendBuf)-payload_size;
		}
		for (int i=0; i < statusLen; i++){
			g_isotpPhySendBuf[payload_size++] = status[i];
		}
	}
	ret = isotp_send(&g_phylink, g_isotpPhySendBuf, payload_size);
}

void NegativeResponseMessageRoutineControl( uint8_t responseCode)
{
	// requirements UDS 889, UDS 892
	g_isotpPhySendBuf[0]= 0x7F;
	g_isotpPhySendBuf[1]= RoutineControl;
	g_isotpPhySendBuf[2]= responseCode;
	payload_size = 3;
	ret = isotp_send(&g_phylink, g_isotpPhySendBuf, payload_size);
}
void PositiveResponseMessageDownloadRequest( uint8_t LengthFormat, uint32_t MaxBlockLength)
{
	uint8_t MaxBlockLengthSize = LengthFormat >> 4;
	uint8_t shift;

	// requirements UDS 926, 929,
	// table 86 in 10747 defines LengthFromat
	g_isotpPhySendBuf[0]= 0x74;
	g_isotpPhySendBuf[1]= LengthFormat;
	// Store MaxBlockLength MSB first
	shift = 8*(MaxBlockLengthSize - 1);
	payload_size = 2;
	for (int i = 0; i < MaxBlockLengthSize; i++) {
		g_isotpPhySendBuf[payload_size++] = (uint8_t)((MaxBlockLength >> shift) & 0xFF);
		shift -= 8;
	}
	ret = isotp_send(&g_phylink, g_isotpPhySendBuf, payload_size);
}
void PositiveResponseMessageTransferData( uint8_t SequenceNumber, uint8_t * data, uint32_t DataLen)
{
	// requirements UDS 998, 1004
	g_isotpPhySendBuf[0]= 0x76;
	g_isotpPhySendBuf[1]= SequenceNumber;
	payload_size = 2;
	// upload data
	if ((data != NULL) && (DataLen != 0)) {
		if (DataLen > (sizeof(g_isotpPhySendBuf)-payload_size)) {
			// Data too big trim
			DataLen = sizeof(g_isotpPhySendBuf)-payload_size;
		}
		for (int i = 0; i < DataLen; i++) {
			g_isotpPhySendBuf[payload_size++] = data[i];
		}
	}
	ret = isotp_send(&g_phylink, g_isotpPhySendBuf, payload_size);
}
void PositiveResponseMessageTransferExit( void )
{
	// requirements UDS 1029
	g_isotpPhySendBuf[0]= 0x7;
	payload_size = 1;
	ret = isotp_send(&g_phylink, g_isotpPhySendBuf, payload_size);
}


void NegativeResponseMessageGeneric( uint8_t SubFunction, uint8_t ResponseCode)
{
	g_isotpPhySendBuf[0]= 0x7F;
	g_isotpPhySendBuf[1]= SubFunction;
	g_isotpPhySendBuf[2]= ResponseCode;
	payload_size = 3;
	ret = isotp_send(&g_phylink, g_isotpPhySendBuf, payload_size);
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
		if (xQueueSend( UDS_message_queue, message, 0 ) == pdTRUE) {
			ret_val = 0;
		}
	}
	return ret_val;
}
#endif
// END VANTEON ADDED
