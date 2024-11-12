/* ###################################################################
**     This component module is auto - generated. Do not modify it.
**     Filename    : CANMapping.h
**     Project     : ECP
**     CAN file    : ECP_EXTERIOR_dbc_2019_46a_2001.dbc
** ###################################################################*/



/*--Includes--*/
#include "S32K144.h"
#include "flexcan_driver.h"
#include "CAN1.h"



#ifndef SOURCES_CANMapping_H_
#define SOURCES_CANMapping_H_



#define NUM_SOLENOIDS 18
#define NUM_SOLENOIDS_BOARD 6
#define NUM_ECPS      3
#define NUM_Stat_Maps      61


void initVEPSMap(void);


typedef enum
{ 
	NONE = 0,
	CRC_SG_ECP_C01_AR_Pkt = 125,
	SQC_SG_ECP_C01_AR_Pkt = 126,
	WnchBrkSol_Stat_ECP = 127,
	TrlrHldSol_Stat_ECP = 128,
	SuspDmpApplySol_Stat_ECP = 129,
	SuspDmpRaiseSol_Stat_ECP = 130,
	SuspDmpRelsSol_Stat_ECP = 131,
	PTO_3_Sol_Stat_ECP = 132,
	PTO_2_Sol_Stat_ECP = 133,
	PTO_1_Sol_Stat_ECP = 134,
	KPinRelSol_Stat_ECP = 135,
	DiffLkRA3_Sol_Stat_ECP = 136,
	DiffLkRA2_Sol_Stat_ECP = 137,
	DiffLkRA1_Sol_Stat_ECP = 138,
	DiffLkIAR_Sol_Stat_ECP = 139,
	DiffLkIAR2_Sol_Stat_ECP = 140,
	AirSldFthWhlSol_Stat_ECP = 141,
	ActvLubMgmtSol_Stat_ECP = 142,
	BrkChkSol_Stat_ECP = 143,
	AuxTxHiPrtSol_Stat_ECP = 144,
	AuxTxLoPrtSol_Stat_ECP = 145,
	AuxTxNeuPrtSol_Stat_ECP = 146,
	AuxTxOvrDrvPrtSol_Stat_ECP = 147,
	AuxTxUndrDrvPrtSol_Stat_ECP = 148,
	LiftAxle1Sol_Stat_ECP = 149,
	LiftAxle2Sol_Stat_ECP = 150,
	LiftAxle3Sol_Stat_ECP = 151,
	LiftAxle4Sol_Stat_ECP = 152,
	DigIn1_Stat_ECP = 153,
	DigIn2_Stat_ECP = 154,
	DigIn3_Stat_ECP = 155,
	DigIn4_Stat_ECP = 156,
	DigIn5_Stat_ECP = 157,
	DigIn6_Stat_ECP = 158,
	OptAirSol1_Stat_ECP = 159,
	OptAirSol2_Stat_ECP = 160,
	SnowDoorEngmnt_Stat_ECP = 161,
	TGB_FA_PrtSol_Stat_ECP = 162,
	TGB_HiRngPrtSol_Stat_ECP = 163,
	TGB_LoRngPrtSol_Stat_ECP = 164,
	TGB_NeuRngPrtSol_Stat_ECP = 165,
	TGB_RA_PrtSol_Stat_ECP = 166,
	TwoSpdAxleSol_Stat_ECP = 167,
	TwoSpdAxleSol_Rear_Stat_ECP = 168,
	CRC_SG_SCA_C23_AR_Pkt = 169,
	SQC_SG_SCA_C23_AR_Pkt = 170,
	WrkBrk_Sol_Stat_ECP = 171,
	AirHrn_Stat = 172,
	OptAirTEM1_XMC3_Sol_Stat_ECP = 173,
	OptAirTEM2_XMC3_Sol_Stat_ECP = 174,
	OptAirTEM3_XMC3_Sol_Stat_ECP = 175,
	OptAirTEM4_XMC3_Sol_Stat_ECP = 176,
	OptAirTEM5_XMC3_Sol_Stat_ECP = 177,
	OptAirTEM6_XMC3_Sol_Stat_ECP = 178,
	OptAirTEM1_XMC4_Sol_Stat_ECP = 179,
	OptAirTEM2_XMC4_Sol_Stat_ECP = 180,
	OptAirTEM3_XMC4_Sol_Stat_ECP = 181,
	OptAirTEM4_XMC4_Sol_Stat_ECP = 182,
	OptAirTEM5_XMC4_Sol_Stat_ECP = 183,
	OptAirTEM6_XMC4_Sol_Stat_ECP = 184,
	SplitShaftEnggmtSol_Stat_ECP = 185,
	SplitShaftDisengmSol_Stat_ECP = 186,
	DiffLkFA1_Stat_ECP = 187,
	SuspDmpApplySol_Cmd_SCA = 45,
	SuspDmpRaiseSol_Cmd_SCA = 46,
	SuspDmpRelsSol_Cmd_SCA = 47,
	PTO_3_Sol_Cmd_SCA = 48,
	PTO_2_Sol_Cmd_SCA = 49,
	PTO_1_Sol_Cmd_SCA = 50,
	KPinRelSol_Cmd_SCA = 51,
	DiffLkRA3_Sol_Cmd_SCA = 52,
	DiffLkRA2_Sol_Cmd_SCA = 53,
	DiffLkRA1_Sol_Cmd_SCA = 54,
	DiffLkIAR_Sol_Cmd_SCA = 55,
	DiffLkIAR2_Sol_Cmd_SCA = 56,
	AirSldFthWhlSol_Cmd_SCA = 57,
	ActvLubMgmtSol_Cmd_SCA = 58,
	BrkChkSol_Cmd_SCA = 59,
	PTO_1_SolOff_Cmd_SCA = 60,
	PTO_2_SolOff_Cmd_SCA = 61,
	PTO_3_SolOff_Cmd_SCA = 62,
	OptAirSw1_Cmd_SCA = 63,
	OptAirSw2_Cmd_SCA = 64,
	WnchBrkSol_Cmd_SCA = 65,
	TrlrHldSol_Cmd_SCA = 66,
	TwoSpdAxleSol_Cmd_XMC = 69,
	not_used1 = 70,
	not_used2 = 71,
	not_used3 = 72,
	not_used4 = 73,
	not_used5 = 74,
	TGB_FA_Sol_Cmd_XMC = 75,
	TGB_RA_Sol_Cmd_XMC = 76,
	TGB_HiRngSol_Cmd_XMC = 77,
	TGB_LoRngSol_Cmd_XMC = 78,
	TGB_NeuRngSol_Cmd_XMC = 79,
	LiftAxle1Sol_Cmd_XMC = 80,
	LiftAxle2Sol_Cmd_XMC = 81,
	LiftAxle3Sol_Cmd_XMC = 82,
	LiftAxle4Sol_Cmd_XMC = 83,
	AuxTxUndrDrvPrtSol_Cmd_XMC = 84,
	AuxTxLoPrtSol_Cmd_XMC = 85,
	AuxTxNeuPrtSol_Cmd_XMC = 86,
	AuxTxOverDrvPrtSol_Cmd_XMC = 87,
	AuxTxHiPrtSol_Cmd_XMC = 88,
	SnowDoorSol_Rq = 125,
	TwoSpdAxleSol_Rear_Cmd_XMC = 89,
	WrkBrk_Sol_Cmd_XMC = 90,
	AirHrn_Cmd_XMC = 91,
	OptAirTEM1_Sol_Cmd_XMC3 = 92,
	OptAirTEM2_Sol_Cmd_XMC3 = 93,
	OptAirTEM3_Sol_Cmd_XMC3 = 94,
	OptAirTEM4_Sol_Cmd_XMC3 = 95,
	OptAirTEM5_Sol_Cmd_XMC3 = 96,
	OptAirTEM6_Sol_Cmd_XMC3 = 97,
	OptAirTEM1_Sol_Cmd_XMC4 = 98,
	OptAirTEM2_Sol_Cmd_XMC4 = 99,
	OptAirTEM3_Sol_Cmd_XMC4 = 100,
	OptAirTEM4_Sol_Cmd_XMC4 = 101,
	OptAirTEM5_Sol_Cmd_XMC4 = 102,
	OptAirTEM6_Sol_Cmd_XMC4 = 103,
	SplitShaftEngg_Cmd = 104,
	SplitShaftDisengg_Cmd = 105,
	DiffLkFA_Rq_SAM = 106,


	LockStr8Sol_Cmd_XMC = 10,
	LockStr8Sol_Stat_ECP = 11,

	OptAirTEM7_Sol_Cmd_XMC3 = 12,
	OptAirTEM8_Sol_Cmd_XMC3 = 13,
	OptAirTEM9_Sol_Cmd_XMC3 = 14,
	OptAirTEM10_Sol_Cmd_XMC3 = 15,
	OptAirTEM11_Sol_Cmd_XMC3 = 16,
	OptAirTEM12_Sol_Cmd_XMC3 = 17,
	OptAirTEM13_Sol_Cmd_XMC3 = 18,
	OptAirTEM14_Sol_Cmd_XMC3 = 19,
	OptAirTEM15_Sol_Cmd_XMC3 = 20,
	OptAirTEM16_Sol_Cmd_XMC3 = 21,
	OptAirTEM17_Sol_Cmd_XMC3 = 22,
	OptAirTEM18_Sol_Cmd_XMC3 = 23,

	OptAirTEM7_XMC3_Sol_Stat_ECP = 24,
	OptAirTEM8_XMC3_Sol_Stat_ECP = 25,
	OptAirTEM9_XMC3_Sol_Stat_ECP = 26,
	OptAirTEM10_XMC3_Sol_Stat_ECP = 27,
	OptAirTEM11_XMC3_Sol_Stat_ECP = 28,
	OptAirTEM12_XMC3_Sol_Stat_ECP = 29,
	OptAirTEM13_XMC3_Sol_Stat_ECP = 30,
	OptAirTEM14_XMC3_Sol_Stat_ECP = 31,
	OptAirTEM15_XMC3_Sol_Stat_ECP = 32,
	OptAirTEM16_XMC3_Sol_Stat_ECP = 33,
	OptAirTEM17_XMC3_Sol_Stat_ECP = 34,
	OptAirTEM18_XMC3_Sol_Stat_ECP = 35,



} controlTypeNames;


/*
typedef enum
{
	NONE = 0,
	CRC_SG_ECP_C01_AR_Pkt = 125,
	SQC_SG_ECP_C01_AR_Pkt = 126,
	WnchBrkSol_Stat_ECP = 127,
	TrlrHldSol_Stat_ECP = 128,
	SuspDmpApplySol_Stat_ECP = 129,
	SuspDmpRaiseSol_Stat_ECP = 130,
	SuspDmpRelsSol_Stat_ECP = 131,
	PTO_3_Sol_Stat_ECP = 132,
	PTO_2_Sol_Stat_ECP = 133,
	PTO_1_Sol_Stat_ECP = 134,
	KPinRelSol_Stat_ECP = 135,
	DiffLkRA3_Sol_Stat_ECP = 136,
	DiffLkRA2_Sol_Stat_ECP = 137,
	DiffLkRA1_Sol_Stat_ECP = 138,
	DiffLkIAR_Sol_Stat_ECP = 139,
	DiffLkIAR2_Sol_Stat_ECP = 140,
	AirSldFthWhlSol_Stat_ECP = 141,
	ActvLubMgmtSol_Stat_ECP = 142,
	BrkChkSol_Stat_ECP = 143,
	AuxTxHiPrtSol_Stat_ECP = 144,
	AuxTxLoPrtSol_Stat_ECP = 145,
	AuxTxNeuPrtSol_Stat_ECP = 146,
	AuxTxOvrDrvPrtSol_Stat_ECP = 147,
	AuxTxUndrDrvPrtSol_Stat_ECP = 148,
	LiftAxle1Sol_Stat_ECP = 149,
	LiftAxle2Sol_Stat_ECP = 150,
	LiftAxle3Sol_Stat_ECP = 151,
	LiftAxle4Sol_Stat_ECP = 152,
	DigIn1_Stat_ECP = 153,
	DigIn2_Stat_ECP = 154,
	DigIn3_Stat_ECP = 155,
	DigIn4_Stat_ECP = 156,
	DigIn5_Stat_ECP = 157,
	DigIn6_Stat_ECP = 158,
	OptAirSol1_Stat_ECP = 159,
	OptAirSol2_Stat_ECP = 160,
	SnowDoorEngmnt_Stat_ECP = 161,
	TGB_FA_PrtSol_Stat_ECP = 162,
	TGB_HiRngPrtSol_Stat_ECP = 163,
	TGB_LoRngPrtSol_Stat_ECP = 164,
	TGB_NeuRngPrtSol_Stat_ECP = 165,
	TGB_RA_PrtSol_Stat_ECP = 166,
	TwoSpdAxleSol_Stat_ECP = 167,
	TwoSpdAxleSol_Rear_Stat_ECP = 168,
	CRC_SG_SCA_C23_AR_Pkt = 169,
	SQC_SG_SCA_C23_AR_Pkt = 170,
	WrkBrk_Sol_Stat_ECP = 171,
	AirHrn_Stat = 172,
}statusTypeNames;
*/

#endif /* SOURCES_CANMapping_H_ */


