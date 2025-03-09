/* ###################################################################
**     This component module is auto - generated. Do not modify it.
**     Filename    : CANMapping.c
**     Project     : ECP
**     CAN file    : ECP_EXTERIOR_dbc_2019_46a_2001.dbc
** ###################################################################*/



/*--Includes--*/
#include "S32K144.h"
#include "flexcan_driver.h"
#include "CANMapping.h"
#include "CAN1.h"



/*--CODE--*/
/*
 * Task: initVEPSMap
 * Input:  void
 * Return:  none
 * Notes:   Initializes a VEPS table programatically
 */


void initVEPSMap(void)
{
solenoidIndexMap[0].controlName = NONE;
solenoidIndexMap[0].ECPName = CRC_SG_ECP_C01_AR_Pkt;
solenoidIndexMap[1].controlName = NONE;
solenoidIndexMap[1].ECPName = SQC_SG_ECP_C01_AR_Pkt;
solenoidIndexMap[2].controlName = WnchBrkSol_Cmd_SCA;
solenoidIndexMap[2].ECPName = WnchBrkSol_Stat_ECP;
solenoidIndexMap[3].controlName = TrlrHldSol_Cmd_SCA;
solenoidIndexMap[3].ECPName = TrlrHldSol_Stat_ECP;
solenoidIndexMap[4].controlName = SuspDmpApplySol_Cmd_SCA;
solenoidIndexMap[4].ECPName = SuspDmpApplySol_Stat_ECP;
solenoidIndexMap[5].controlName = SuspDmpRaiseSol_Cmd_SCA;
solenoidIndexMap[5].ECPName = SuspDmpRaiseSol_Stat_ECP;
solenoidIndexMap[6].controlName = SuspDmpRelsSol_Cmd_SCA;
solenoidIndexMap[6].ECPName = SuspDmpRelsSol_Stat_ECP;
solenoidIndexMap[7].controlName = PTO_3_Sol_Cmd_SCA;
solenoidIndexMap[7].ECPName = PTO_3_Sol_Stat_ECP;
solenoidIndexMap[8].controlName = PTO_2_Sol_Cmd_SCA;
solenoidIndexMap[8].ECPName = PTO_2_Sol_Stat_ECP;
solenoidIndexMap[9].controlName = PTO_1_Sol_Cmd_SCA;
solenoidIndexMap[9].ECPName = PTO_1_Sol_Stat_ECP;
solenoidIndexMap[10].controlName = KPinRelSol_Cmd_SCA;
solenoidIndexMap[10].ECPName = KPinRelSol_Stat_ECP;
solenoidIndexMap[11].controlName = DiffLkRA3_Sol_Cmd_SCA;
solenoidIndexMap[11].ECPName = DiffLkRA3_Sol_Stat_ECP;
solenoidIndexMap[12].controlName = DiffLkRA2_Sol_Cmd_SCA;
solenoidIndexMap[12].ECPName = DiffLkRA2_Sol_Stat_ECP;
solenoidIndexMap[13].controlName = DiffLkRA1_Sol_Cmd_SCA;
solenoidIndexMap[13].ECPName = DiffLkRA1_Sol_Stat_ECP;
solenoidIndexMap[14].controlName = DiffLkIAR_Sol_Cmd_SCA;
solenoidIndexMap[14].ECPName = DiffLkIAR_Sol_Stat_ECP;
solenoidIndexMap[15].controlName = DiffLkIAR2_Sol_Cmd_SCA;
solenoidIndexMap[15].ECPName = DiffLkIAR2_Sol_Stat_ECP;
solenoidIndexMap[16].controlName = AirSldFthWhlSol_Cmd_SCA;
solenoidIndexMap[16].ECPName = AirSldFthWhlSol_Stat_ECP;
solenoidIndexMap[17].controlName = ActvLubMgmtSol_Cmd_SCA;
solenoidIndexMap[17].ECPName = ActvLubMgmtSol_Stat_ECP;
solenoidIndexMap[18].controlName = BrkChkSol_Cmd_SCA;
solenoidIndexMap[18].ECPName = BrkChkSol_Stat_ECP;
solenoidIndexMap[19].controlName = AuxTxHiPrtSol_Cmd_XMC;
solenoidIndexMap[19].ECPName = AuxTxHiPrtSol_Stat_ECP;
solenoidIndexMap[20].controlName = AuxTxLoPrtSol_Cmd_XMC;
solenoidIndexMap[20].ECPName = AuxTxLoPrtSol_Stat_ECP;
solenoidIndexMap[21].controlName = AuxTxNeuPrtSol_Cmd_XMC;
solenoidIndexMap[21].ECPName = AuxTxNeuPrtSol_Stat_ECP;
solenoidIndexMap[22].controlName = AuxTxOverDrvPrtSol_Cmd_XMC;
solenoidIndexMap[22].ECPName = AuxTxOvrDrvPrtSol_Stat_ECP;
solenoidIndexMap[23].controlName = AuxTxUndrDrvPrtSol_Cmd_XMC;
solenoidIndexMap[23].ECPName = AuxTxUndrDrvPrtSol_Stat_ECP;
solenoidIndexMap[24].controlName = LiftAxle1Sol_Cmd_XMC;
solenoidIndexMap[24].ECPName = LiftAxle1Sol_Stat_ECP;
solenoidIndexMap[25].controlName = LiftAxle2Sol_Cmd_XMC;
solenoidIndexMap[25].ECPName = LiftAxle2Sol_Stat_ECP;
solenoidIndexMap[26].controlName = LiftAxle3Sol_Cmd_XMC;
solenoidIndexMap[26].ECPName = LiftAxle3Sol_Stat_ECP;
solenoidIndexMap[27].controlName = LiftAxle4Sol_Cmd_XMC;
solenoidIndexMap[27].ECPName = LiftAxle4Sol_Stat_ECP;
solenoidIndexMap[28].controlName = NONE;
solenoidIndexMap[28].ECPName = DigIn1_Stat_ECP;
solenoidIndexMap[29].controlName = NONE;
solenoidIndexMap[29].ECPName = DigIn2_Stat_ECP;
solenoidIndexMap[30].controlName = NONE;
solenoidIndexMap[30].ECPName = DigIn3_Stat_ECP;
solenoidIndexMap[31].controlName = NONE;
solenoidIndexMap[31].ECPName = DigIn4_Stat_ECP;
solenoidIndexMap[32].controlName = NONE;
solenoidIndexMap[32].ECPName = DigIn5_Stat_ECP;
solenoidIndexMap[33].controlName = NONE;
solenoidIndexMap[33].ECPName = DigIn6_Stat_ECP;
solenoidIndexMap[34].controlName = OptAirSw1_Cmd_SCA;
solenoidIndexMap[34].ECPName = OptAirSol1_Stat_ECP;
solenoidIndexMap[35].controlName = OptAirSw2_Cmd_SCA;
solenoidIndexMap[35].ECPName = OptAirSol2_Stat_ECP;
solenoidIndexMap[36].controlName = SnowDoorSol_Rq;
solenoidIndexMap[36].ECPName = SnowDoorEngmnt_Stat_ECP;
solenoidIndexMap[37].controlName = TGB_FA_Sol_Cmd_XMC;
solenoidIndexMap[37].ECPName = TGB_FA_PrtSol_Stat_ECP;
solenoidIndexMap[38].controlName = TGB_HiRngSol_Cmd_XMC;
solenoidIndexMap[38].ECPName = TGB_HiRngPrtSol_Stat_ECP;
solenoidIndexMap[39].controlName = TGB_LoRngSol_Cmd_XMC;
solenoidIndexMap[39].ECPName = TGB_LoRngPrtSol_Stat_ECP;
solenoidIndexMap[40].controlName = TGB_NeuRngSol_Cmd_XMC;
solenoidIndexMap[40].ECPName = TGB_NeuRngPrtSol_Stat_ECP;
solenoidIndexMap[41].controlName = TGB_RA_Sol_Cmd_XMC;
solenoidIndexMap[41].ECPName = TGB_RA_PrtSol_Stat_ECP;
solenoidIndexMap[42].controlName = TwoSpdAxleSol_Cmd_XMC;
solenoidIndexMap[42].ECPName = TwoSpdAxleSol_Stat_ECP;
solenoidIndexMap[43].controlName = TwoSpdAxleSol_Rear_Cmd_XMC;
solenoidIndexMap[43].ECPName = TwoSpdAxleSol_Rear_Stat_ECP;
solenoidIndexMap[44].controlName = WrkBrk_Sol_Cmd_XMC;
solenoidIndexMap[44].ECPName = WrkBrk_Sol_Stat_ECP;
solenoidIndexMap[45].controlName = AirHrn_Cmd_XMC;
solenoidIndexMap[45].ECPName = AirHrn_Stat;
solenoidIndexMap[46].controlName = OptAirTEM1_Sol_Cmd_XMC3;
solenoidIndexMap[46].ECPName = OptAirTEM1_XMC3_Sol_Stat_ECP;
solenoidIndexMap[47].controlName = OptAirTEM2_Sol_Cmd_XMC3;
solenoidIndexMap[47].ECPName = OptAirTEM2_XMC3_Sol_Stat_ECP;
solenoidIndexMap[48].controlName = OptAirTEM3_Sol_Cmd_XMC3;
solenoidIndexMap[48].ECPName = OptAirTEM3_XMC3_Sol_Stat_ECP;
solenoidIndexMap[49].controlName = OptAirTEM4_Sol_Cmd_XMC3;
solenoidIndexMap[49].ECPName = OptAirTEM4_XMC3_Sol_Stat_ECP;
solenoidIndexMap[50].controlName = OptAirTEM5_Sol_Cmd_XMC3;
solenoidIndexMap[50].ECPName = OptAirTEM5_XMC3_Sol_Stat_ECP;
solenoidIndexMap[51].controlName = OptAirTEM6_Sol_Cmd_XMC3;
solenoidIndexMap[51].ECPName = OptAirTEM6_XMC3_Sol_Stat_ECP;
solenoidIndexMap[52].controlName = OptAirTEM1_Sol_Cmd_XMC4;
solenoidIndexMap[52].ECPName = OptAirTEM1_XMC4_Sol_Stat_ECP;
solenoidIndexMap[53].controlName = OptAirTEM2_Sol_Cmd_XMC4;
solenoidIndexMap[53].ECPName = OptAirTEM2_XMC4_Sol_Stat_ECP;
solenoidIndexMap[54].controlName = OptAirTEM3_Sol_Cmd_XMC4;
solenoidIndexMap[54].ECPName = OptAirTEM3_XMC4_Sol_Stat_ECP;
solenoidIndexMap[55].controlName = OptAirTEM4_Sol_Cmd_XMC4;
solenoidIndexMap[55].ECPName = OptAirTEM4_XMC4_Sol_Stat_ECP;
solenoidIndexMap[56].controlName = OptAirTEM5_Sol_Cmd_XMC4;
solenoidIndexMap[56].ECPName = OptAirTEM5_XMC4_Sol_Stat_ECP;
solenoidIndexMap[57].controlName = OptAirTEM6_Sol_Cmd_XMC4;
solenoidIndexMap[57].ECPName = OptAirTEM6_XMC4_Sol_Stat_ECP;
solenoidIndexMap[58].controlName = SplitShaftEngg_Cmd;
solenoidIndexMap[58].ECPName = SplitShaftEnggmtSol_Stat_ECP;
solenoidIndexMap[59].controlName = SplitShaftDisengg_Cmd;
solenoidIndexMap[59].ECPName = SplitShaftDisengmSol_Stat_ECP;
solenoidIndexMap[60].controlName = DiffLkFA_Rq_SAM;
solenoidIndexMap[60].ECPName = DiffLkFA1_Stat_ECP;

solenoidIndexMap[61].controlName = OptAirTEM7_Sol_Cmd_XMC3 ;
solenoidIndexMap[61].ECPName = OptAirTEM7_XMC3_Sol_Stat_ECP ;
solenoidIndexMap[62].controlName = OptAirTEM8_Sol_Cmd_XMC3 ;
solenoidIndexMap[62].ECPName = OptAirTEM8_XMC3_Sol_Stat_ECP ;
solenoidIndexMap[63].controlName = OptAirTEM9_Sol_Cmd_XMC3 ;
solenoidIndexMap[63].ECPName = OptAirTEM9_XMC3_Sol_Stat_ECP ;
solenoidIndexMap[64].controlName = OptAirTEM10_Sol_Cmd_XMC3 ;
solenoidIndexMap[64].ECPName = OptAirTEM10_XMC3_Sol_Stat_ECP ;
solenoidIndexMap[65].controlName = OptAirTEM11_Sol_Cmd_XMC3 ;
solenoidIndexMap[65].ECPName = OptAirTEM11_XMC3_Sol_Stat_ECP ;
solenoidIndexMap[66].controlName = OptAirTEM12_Sol_Cmd_XMC3 ;
solenoidIndexMap[66].ECPName = OptAirTEM12_XMC3_Sol_Stat_ECP ;
solenoidIndexMap[67].controlName = OptAirTEM13_Sol_Cmd_XMC3 ;
solenoidIndexMap[67].ECPName = OptAirTEM13_XMC3_Sol_Stat_ECP ;
solenoidIndexMap[68].controlName = OptAirTEM14_Sol_Cmd_XMC3 ;
solenoidIndexMap[68].ECPName = OptAirTEM14_XMC3_Sol_Stat_ECP ;
solenoidIndexMap[69].controlName = OptAirTEM15_Sol_Cmd_XMC3 ;
solenoidIndexMap[69].ECPName = OptAirTEM15_XMC3_Sol_Stat_ECP ;
solenoidIndexMap[70].controlName = OptAirTEM16_Sol_Cmd_XMC3 ;
solenoidIndexMap[70].ECPName = OptAirTEM16_XMC3_Sol_Stat_ECP ;
solenoidIndexMap[71].controlName = OptAirTEM17_Sol_Cmd_XMC3 ;
solenoidIndexMap[71].ECPName = OptAirTEM17_XMC3_Sol_Stat_ECP ;
solenoidIndexMap[72].controlName = OptAirTEM18_Sol_Cmd_XMC3 ;
solenoidIndexMap[72].ECPName = OptAirTEM18_XMC3_Sol_Stat_ECP ;

solenoidIndexMap[73].controlName = LockStr8Sol_Cmd_XMC  ;
solenoidIndexMap[73].ECPName = LockStr8Sol_Stat_ECP  ;

}
