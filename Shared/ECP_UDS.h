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

/*
 * Defines for hardware and software version number
 */
#define HWYEAR	19
#define HWWEEK	31
#define HWPATCH	0

#define SWYEAR	19
#define SWWEEK	31
#define SWPATCH	0

#define	ECUModel_NUMBER 1


/*
 * Variable declares
 */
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

// VANTEON ADDED
/* Negative Response Message Definition - Security Access */
typedef enum {
	//SubFunctionNotSupported = 0x12, //ALREADY DECLARED ABOVE
	//IncorrectMessageLengthOrInvalidFormat = 0x13, //ALREADY DECLARED ABOVE
	//ConditionsNotCorrect = 0x22, //ALREADY DECLARED ABOVE
	RequestSequenceError =0x24,
	SecurityAccessDenied = 0x33,
	InvalidKey = 0x35,
	RequiredTimeDelayNotExpired = 0x37,
	GeneralPromgrammingFailure = 0x72,
	RequestCorrectRecievedResponsePending = 0x78,
	ServiceNotSupportedInActiveSession = 0x7F,
} ExtendedNegativeResponseTroubleCode;


// end VANTEON ADDED

/* Communication Control Types */
typedef enum {
	EnableRxAndTx,
	EnableRxAndDisableTx,
} CommunicationControlTypes;

/* data Identifiers Types */
typedef enum {
	ReprogrammingAttemptCounter = 0x100,
	HistoricalInterrogationRecord = 0x101,
	VINOdometerCounter = 0x103,
	VINOdometerCounterLimit = 0x104,
	ConfigurationWriteCounter = 0x109,
	AdjustBlockSizeandSTminParameter = 0x10b,
	NumberOfAvailableAnalogValues = 0x1d00,		//done
	NumberOfAvailableDiscreteValueBytes = 0x1e00,		//done
	CompatibilityList = 0xe000,
	ActiveDiagnosticInformation = 0xf100,
	ECUConfiguration = 0xf10b,
	DiagnosticSpecificationInformation = 0xf10d,	//done
	MBTruckECUIdentificationHW = 0xf116,
	FreightlinerECUIdentificationHW = 0xf117,
	MFTBCECUIdentificationHW = 0xf118,
	MBTruckECUIdentificationSW = 0xf126,
	FreightlinerECUIdentificationSW = 0xf127,
	MFTBCECUIdentificationSW = 0xf128,
	HardwareVersionInformation = 0xf150,	//done
	SoftwareVersionInformation = 0xf151,	//done
	BootSoftwareVersionInformation = 0xf153,
	HardwareSupplierIdentification = 0xf154,
	SoftwareSupplierIdentification = 0xf155,
	ECUModelType = 0xf159,	//done
	WriteSWFingerPrint = 0xf15a,
	ReadSoftwareFingerprint = 0xf15b,
	WriteConfigurationFingerprint = 0xf15c,
	ReadConfigurationFingerprint = 0xf15d,
	ECUSerialNumber = 0xF18c,	//done
	VINOriginal = 0xF190,
	SystemSupplierECUHardwarePartNumber = 0xF192,	//done
	SystemSupplierECUHardwareVersionNumber = 0xF193,	//done
	SystemSupplierECUSoftwarePartNumber = 0xF194,	//done
	SystemSupplierECUSoftwareVersionNumber = 0xF195,	//done
	VINCurrent = 0xF1a0,
	DiagnosticSpecificationVersionInformationStandardizedDiagnosticData = 0xF1a2,	//done
	RemoteDiagnosisInformation = 0xF200,



	VESPTable = 0x200,	//done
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

	// VANTEON ADDED
	SecurityAccessRequestSeedProgrammingPPR = 0x11,
	SecurityAccessSendKeyProgrammingPPR = 0x12,
	StopRoutinePPR  = 0x02,
	RequestRoutineResults = 0x03,
	StopRoutineNPPR  = 0x82,
	// End VANTEON ADDED

} UdsSubFunctions;

// VANTEON ADDED

#ifdef FLASHLOADER
typedef struct{
	uint8_t data[16];
	int size;
}UDS_message_t;
#endif

// Data Identifiers section 12.1 Table 12.1-1 in 10761
/*
typedef enum {
	ActiveDiagnosticInfo = 0xF100,  // same for application and boot mode
	// HW and SW part numbers need further definition ( see table 12.1-1 in 10761 )
	HardwarePartNumber = 0xF110,	// defined as 0xF11x
	SoftwarePartNumber = 0xF120,	// defined as 0xF12x
	HardwareVersionInformation = 0xF150,
	SoftwareVersionInformation = 0xF151,
	BootSoftwareVersionInformation = 0xF153,
	SoftwareSupplierIdentification = 0xF154,
	HardwareSupplierIdentification = 0xF155,
	WriteSWFingerPrint = 0xF15A,
	ReadSWFingerPrint  = 0xF15B,
	ProgrammingAttemptCounter = 0x0100,
	StandardFBLSWPackageInformation = 0xEF02,
	BootloaderImplementationSpecification = 0xF10D,
	BootloaderImplementationSpecificationSDD = 0xF1A2,
} UdsDataIdentifier;
*/
typedef enum {
	RoutineEraseMemory = 0xFF00,
	RoutineCheckMemory = 0xFF04,
	RoutineControlFailSafeReaction = 0xFF05,
	RoutineCheckCompatibilityDependencies = 0xFF06,

}UdsRoutineIdentifier;


// end VANTEON ADDED

/* Alloc IsoTpLink  */
IsoTpLink g_phylink, g_funclink;

/* Allocate send and receive buffer  in RAM */
uint8_t g_isotpPhyRecvBuf[512];
uint8_t g_isotpPhySendBuf[512];
/* currently functional addressing is not supported with multi-frame messages */
uint8_t g_isotpFuncRecvBuf[8];
uint8_t g_isotpFuncSendBuf[8];

//VANTEON ADDED
#ifdef FLASHLOADER
int UDS_SendMessage(UDS_message_t* message);
#endif
//END VANTEON ADDED

#endif /* SOURCES_ECP_UDS_H_ */
