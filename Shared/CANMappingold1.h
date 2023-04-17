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
#define NUM_Stat_Maps      44


void initVEPSMap();


typedef enum
{ 
	NONE = 0,
	CRC_SG_ECP_C01_AR_Pkt = 1,
	SQC_SG_ECP_C01_AR_Pkt = 2,
	WnchBrkSol_Stat_ECP = 3,
	TrlrHldSol_Stat_ECP = 4,
	SuspDmpApplySol_Stat_ECP = 5,
	SuspDmpRaiseSol_Stat_ECP = 6,
	SuspDmpRelsSol_Stat_ECP = 7,
	PTO_3_Sol_Stat_ECP = 8,
	PTO_2_Sol_Stat_ECP = 9,
	PTO_1_Sol_Stat_ECP = 10,
	KPinRelSol_Stat_ECP = 11,
	DiffLkRA3_Sol_Stat_ECP = 12,
	DiffLkRA2_Sol_Stat_ECP = 13,
	DiffLkRA1_Sol_Stat_ECP = 14,
	DiffLkIAR_Sol_Stat_ECP = 15,
	DiffLkIAR2_Sol_Stat_ECP = 16,
	AirSldFthWhlSol_Stat_ECP = 17,
	ActvLubMgmtSol_Stat_ECP = 18,
	BrkChkSol_Stat_ECP = 19,
	AuxTxHiPrtSol_Stat_ECP = 20,
	AuxTxLoPrtSol_Stat_ECP = 21,
	AuxTxNeuPrtSol_Stat_ECP = 22,
	AuxTxOvrDrvPrtSol_Stat_ECP = 23,
	AuxTxUndrDrvPrtSol_Stat_ECP = 24,
	LiftAxle1Sol_Stat_ECP = 25,
	LiftAxle2Sol_Stat_ECP = 26,
	LiftAxle3Sol_Stat_ECP = 27,
	LiftAxle4Sol_Stat_ECP = 28,
	DigIn1_Stat_ECP = 29,
	DigIn2_Stat_ECP = 30,
	DigIn3_Stat_ECP = 31,
	DigIn4_Stat_ECP = 32,
	DigIn5_Stat_ECP = 33,
	DigIn6_Stat_ECP = 34,
	OptAirSol1_Stat_ECP = 35,
	OptAirSol2_Stat_ECP = 36,
	SnowDoorEngmnt_Stat_ECP = 37,
	TGB_FA_PrtSol_Stat_ECP = 38,
	TGB_HiRngPrtSol_Stat_ECP = 39,
	TGB_LoRngPrtSol_Stat_ECP = 40,
	TGB_NeuRngPrtSol_Stat_ECP = 41,
	TGB_RA_PrtSol_Stat_ECP = 42,
	TwoSpdAxleSol_Stat_ECP = 43,
	TwoSpdAxleSol_Rear_Stat_ECP = 44,
	CRC_SG_SCA_C23_AR_Pkt = 45,
	SQC_SG_SCA_C23_AR_Pkt = 46,
	SuspDmpApplySol_Cmd_SCA = 47,
	SuspDmpRaiseSol_Cmd_SCA = 48,
	SuspDmpRelsSol_Cmd_SCA = 49,
	PTO_3_Sol_Cmd_SCA = 50,
	PTO_2_Sol_Cmd_SCA = 51,
	PTO_1_Sol_Cmd_SCA = 52,
	KPinRelSol_Cmd_SCA = 53,
	DiffLkRA3_Sol_Cmd_SCA = 54,
	DiffLkRA2_Sol_Cmd_SCA = 55,
	DiffLkRA1_Sol_Cmd_SCA = 56,
	DiffLkIAR_Sol_Cmd_SCA = 57,
	DiffLkIAR2_Sol_Cmd_SCA = 58,
	AirSldFthWhlSol_Cmd_SCA = 59,
	ActvLubMgmtSol_Cmd_SCA = 60,
	BrkChkSol_Cmd_SCA = 61,
	PTO_1_SolOff_Cmd_SCA = 62,
	PTO_2_SolOff_Cmd_SCA = 63,
	PTO_3_SolOff_Cmd_SCA = 64,
	OptAirSw1_Cmd_SCA = 65,
	OptAirSw2_Cmd_SCA = 66,
	WnchBrkSol_Cmd_SCA = 67,
	TrlrHldSol_Cmd_SCA = 68,
	TwoSpdAxleSol_Cmd_XMC = 69,
	TGB_FA_Sol_Cmd_XMC = 70,
	TGB_RA_Sol_Cmd_XMC = 71,
	TGB_HiRngSol_Cmd_XMC = 72,
	TGB_LoRngSol_Cmd_XMC = 73,
	TGB_NeuRngSol_Cmd_XMC = 74,
	LiftAxle1Sol_Cmd_XMC = 75,
	LiftAxle2Sol_Cmd_XMC = 76,
	LiftAxle3Sol_Cmd_XMC = 77,
	LiftAxle4Sol_Cmd_XMC = 78,
	AuxTxUndrDrvPrtSol_Cmd_XMC = 79,
	AuxTxLoPrtSol_Cmd_XMC = 80,
	AuxTxNeuPrtSol_Cmd_XMC = 81,
	AuxTxOverDrvPrtSol_Cmd_XMC = 82,
	AuxTxHiPrtSol_Cmd_XMC = 83,
	SnowDoorSol_Rq = 84,
	TwoSpdAxleSol_Rear_Cmd_XMC = 85,
} controlTypeNames;


#endif /* SOURCES_CANMapping_H_ */


