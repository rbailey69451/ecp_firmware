/*
 * ECP_UDS.h
 *
 *  Created on: Jun 26, 2019
 *      Author: RBailey
 */

#ifndef SOURCES_ECP_UDS_H_
#define SOURCES_ECP_UDS_H_

/*--Includes--*/
#include <ECP_MASTER_DEFS.h>
#include "CANMapping.h"
#include "canCom1.h"
#include "timers.h"
#include "flash1.h"
#include "isotp.h"


uint8_t	UDSMode,ComMode,TesterPresentStat,DTCSetting;

void IMI_UDS(void * argument);

/* Diagnostic Session Types */
typedef enum {
	DefaultSession,
	ProgrammingSession,
	ExtendedDiagnosticSession,
} DiagnosticSessionTypes;

/* Negative Response Message Definition - Diagnostic Session Control types */
typedef enum {
	SubFunctionNotSupported = 0x12,
	IncorrectMessageLengthOrInvalidFormat = 0x13,
	ConditionsNotCorrect = 0x22,
	RequestOutOfRange = 0x31,
} DiagnosticSessionControlNegativeResponseTroubleCode;

/* Communication Control Types */
typedef enum {
	EnableRxAndTx,
	EnableRxAndDisableTx,
} CommunicationControlTypes;

/* data Identifiers Types */
typedef enum {
	VESPTable = 0x200,
	WaitForSleep = 0x201,
} DataIdentifierTypes;

/* Control DTC Setting */
typedef enum {
	On,
	Off,
} DTCSettingTypes;

/* UDS SID Codes */
typedef enum {
	DiagnosticSessionControl = 0x10,
	EcuReset = 0x11,
	ClearDiagnosticInformation = 0x14,
	ReadDTCInformation = 0x19,
	ReadDataByIdentifier = 0x22,
	SecurityAccess = 0x27,
	CommunicationControl = 0x28,
	WriteDataByIdentifier = 0x2e,
	RoutineControl = 0x31,
	RequestDownload = 0x34,
	TransferData = 0x36,
	RequestTransferExit = 0x37,
	TesterPresent = 0x3e,
	ControlDtcSetting = 0x85,
} UdsSidCodes;

/*
 * 	UDS Sub Functions
 * 	note: 	PPR = Positive Response Required
 * 			NPPR = No Positive Response Required
 */
typedef enum {
	DefaultSessionPPR = 0x01,
	ProgrammingSessionPPR = 0x02,
	ExtendedDiagnosticSessionPPR = 0x03,
	ExtendedDiagnosticSessionNPPR = 0x83,

	HardResetPPR = 0x01,
	HardResetNPPR = 0x81,

	ReportNumberOfDTCByStatusMask = 0x01,
	ReportDTCByStatusMask = 0x02,
	ReportDTCExtendedDataByDTCNumber = 0x06,
	ReportSupportedDTCs = 0x0a,
	ReportMirrorMemoryDTCByStatusMask = 0x0f,
	ReportMirrorMemoryDTCExtendedDataByDTCNumber = 0x10,
	ReportNumberOfMirrorMemoryDTCByStatusMask = 0x11,

	EnableRxAndTxPPR = 0x00,
	EnableRxAndDisableTxPPR = 0x01,
	EnableRxAndTxNPPR = 0x80,
	EnableRxAndDisableTxNPPR = 0x81,

	StartRoutinePPR = 0x01,
	StartRoutineNPPR = 0x81,

	TesterPresentPPR = 0x00,
	TesterPresentNPPR = 0x80,

	ControlDTCSettingOnPPR = 0x01,
	ControlDTCSettingOffPPR = 0x02,
	ControlDTCSettingOnNPPR = 0x81,
	ControlDTCSettingOffNPPR = 0x82,

} UdsSubFunctions;


/* Alloc IsoTpLink  */
IsoTpLink g_phylink, g_funclink;

/* Allocate send and receive buffer  in RAM */
uint8_t g_isotpPhyRecvBuf[512];
uint8_t g_isotpPhySendBuf[512];
/* currently functional addressing is not supported with multi-frame messages */
uint8_t g_isotpFuncRecvBuf[8];
uint8_t g_isotpFuncSendBuf[8];

#endif /* SOURCES_ECP_UDS_H_ */
