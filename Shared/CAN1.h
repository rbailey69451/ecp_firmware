/*
 * CAN1.h
 *
 * Edited by R. Bailey
 * 3/25/19
 * 3/29/19	clean up of unused structures and function prototypes
 *

 *  Created on: Jan 8, 2019
 *      Author: dskinner
 */

#ifndef SOURCES_CAN1_H_
#define SOURCES_CAN1_H_

/*--Includes--*/
#include <ECP_MASTER_DEFS.h>
#include "CANMapping.h"
#include "canCom1.h"
#include "timers.h"
#include "flash1.h"
#include "isotp_link.h"


/*--Definitions--*/

#define	STATUS1_CYCLE_TIME			100			/*Cycle time in ms for the ECP status update*/

/*Function List*/

#define CAN_INST_1 0	/*CAN instance 1 (channel 1)*/
/* Definition of power modes indexes, as configured in Power Manager Component
 *  Refer to the Reference Manual for details about the power modes.
 */
#define RUN   (0u) /* Run                 */
#define VLPR  (1u) /* Very low power run  */
#define STOP1 (2u) /* Stop option 1       */
#define STOP2 (3u) /* Stop option 2       */
#define VLPS  (4u) /* Very low power stop */


/*--Public Prototypes--*/
TimerHandle_t  xOneShotTimer, xOneShotTimer2,mstimer;
BaseType_t xTimer1Started;
status_t MCALstatus,retV;

//status_t ret;        /* Store the driver APIs return code */
//uint32_t address;
//uint32_t size;


uint8_t	SenderId_UDS;
uint8_t	ReeciverId_UDS;

uint8_t		ing_switch_status, ing_switch_status_last,ready_to_sleep;

/* Declare a FLASH config struct which initialized by FlashInit, and will be used by all flash operations */
flash_ssd_config_t flashSSDConfig;


//check if valid input
AppStatusTypeDef CAN1_Init(void);
void CAN1_Rec_Init(void);
void initVEPS(void);
void GoToSleep(void);
status_t sendCan1Message(uint8_t instance, uint8_t mailBoxId, const flexcan_data_info_t *txInfo, uint32_t canMsgId, const uint8_t *messageData);


/*Value Defines*/
typedef enum
{
	AWAKE =			0x0,
	SLEEPING = 		0x1,
	GO_TO_SLEEP =	0x2,
	WAKEUP =		0x3,
	WAKEING = 		0x4,
} sleepValueDefines;

/*Value Defines*/
typedef enum
{
	DISENGG =			0x0,
	ENGG = 				0x1,
	ERR = 				0x2,
	SNA = 				0x3
} twobitValueDefines;

/*Structure Defines*/

/* message name defines */

twobitValueDefines get_status(controlTypeNames);


typedef enum
{
	OPEN_VALVE,
	CLOSE_VALVE
} valveCommand;


/*
**define structure for ECP_CAL_ID
**all bitfields start filling at least sig bit (little endian)
*/
typedef union
{
	struct
	{
		uint32_t Sol_Cal1 : 8;
		uint32_t Sol_Cal2 : 8;
		uint32_t Sol_Cal3 : 8;
		uint32_t Sol_Cal4 : 8;
	} values;
	uint32_t data_reg;
} ecp_cal_message_0_32;

typedef union
{
	struct
	{
		uint32_t Sol_Cal5 : 8;
		uint32_t Sol_Cal6 : 8;
		uint32_t DigIn_Cal1 : 1;
		uint32_t DigIn_Cal2 : 1;
		uint32_t DigIn_Cal3 : 1;
		uint32_t DigIn_Cal4 : 1;
		uint32_t DigIn_Cal5 : 1;
		uint32_t DigIn_Cal6 : 1;
		uint32_t NONE		: 2;

		uint32_t Ignition_Time_Cal : 8;

	} values;
	uint32_t data_reg;
} ecp_cal_message_32_64;


/*                                       
**define structure for ecpcan1_ID
**all bitfields start filling at least sig bit (little endian)
*/

typedef union
{
	struct
	{
		uint32_t CRC_SG_ECP_C01_AR_Pkt : 8;
		uint32_t SQC_SG_ECP_C01_AR_Pkt : 4;
		uint32_t WnchBRKSol_Stat_ECP : 2;
		uint32_t TrlrHldSol_Stat_ECP : 2;
		uint32_t SuspDmpApplySol_Stat_ECP : 2;
		uint32_t SuspDmpRaiseSol_Stat_ECP : 2;
		uint32_t SuspDmpRelsSol_Stat_ECP : 2;
		uint32_t PTO_3_Sol_Stat_ECP : 2;
		uint32_t PTO_2_Sol_Stat_ECP : 2;
		uint32_t PTO_1_Sol_Stat_ECP : 2;
		uint32_t KPinRelSol_Stat_ECP : 2;
		uint32_t DiffLkRA3_Sol_Stat_ECP : 2;
	} values;
	uint32_t data_reg;
} ecpcan1_message_0_32;

typedef union
{
	struct
	{
		uint32_t DiffLkRA2_Sol_Stat_ECP : 2;
		uint32_t DiffLkRA1_Sol_Stat_ECP : 2;
		uint32_t DiffLkIAR_Sol_Stat_ECP : 2;
		uint32_t DiffLkIAR2_Sol_Stat_ECP : 2;

		uint32_t AirSldFthWhlSol_stat_ECP : 2;
		uint32_t ActvLubMgmtSol_stat_ECP : 2;
		uint32_t BrkChkSol_Stat_ECP : 2;
		uint32_t AuxTxHiPrtSol_Stat_ECP : 2;

		uint32_t AuxTxLoPrtSol_Stat_ECP : 2;
		uint32_t AuxTxNeuPrtSol_Stat_ECP : 2;
		uint32_t AuxTxOvrPrtSol_Stat_ECP : 2;
		uint32_t AuxTxUndrPrtSol_Stat_ECP : 2;

		uint32_t LiftAxle1Sol_Stat_ECP : 2;
		uint32_t LiftAxle2Sol_stat_ECP : 2;
		uint32_t LiftAxle3Sol_stat_ECP : 2;
		uint32_t LiftAxle4Sol_stat_ECP : 2;
	} values;
	uint32_t data_reg;
} ecpcan1_message_32_64;


/*                                       
**define structure for ecpcan2_ID
*/
typedef union
{
	struct
	{
		uint32_t DigIn1_Stat_ECP: 2;
		uint32_t DigIn2_Stat_ECP: 2;
		uint32_t DigIn3_Stat_ECP: 2;
		uint32_t DigIn4_Stat_ECP: 2;
		uint32_t DigIn5_Stat_ECP: 2;
		uint32_t DigIn6_Stat_ECP: 2;
		uint32_t TGB_FA_PrtSol_Stat_ECP: 2; 
		uint32_t TGB_RA_PrtSol_Stat_ECP: 2;
		uint32_t TGB_LoRngPrtSol_Stat_ECP: 2;
		uint32_t TGB_HiRngPrtSol_Stat_ECP: 2;
		uint32_t TGB_NeuRngPrtSol_Stat_ECP: 2;
		uint32_t TwoSpdAxleSol_Stat_ECP : 2;
		uint32_t OptAirSol1_Stat_ECP : 2;
		uint32_t OptAirSol2_Stat_ECP : 2;
		uint32_t SnowDoorEngmnt_Stat_ECP : 2;
		uint32_t WrkBrk_Sol_Stat_ECP : 2;

	} values;
	uint32_t data_reg;
} ecpcan2_message_0_32;


typedef union
{
	struct
	{
		uint32_t AirHrn_Stat : 2;
		uint32_t SplitShaftEnggmtSol_Stat_ECP : 2;
		uint32_t SplitShaftDisengmSol_Stat_ECP : 2;
		uint32_t DiffLkFA1_Stat_ECP : 2;
		uint32_t LockStr8Sol_Stat_ECP : 2;
//		uint32_t : 0; //nothing in the most sig for this type
	} values;
	uint32_t data_reg;
} ecpcan2_message_32_64;

/*
**define structure for ecpcan2_ID
*/
typedef union
{
	struct
	{
		uint32_t TwoSpdAxleSol_Rear_Stat_ECP: 2;
		uint32_t OptAirTEM1_XMC3_Sol_Stat_ECP: 2;
		uint32_t OptAirTEM2_XMC3_Sol_Stat_ECP: 2;
		uint32_t OptAirTEM3_XMC3_Sol_Stat_ECP: 2;
		uint32_t OptAirTEM4_XMC3_Sol_Stat_ECP: 2;
		uint32_t OptAirTEM5_XMC3_Sol_Stat_ECP: 2;
		uint32_t OptAirTEM6_XMC3_Sol_Stat_ECP: 2;
		uint32_t OptAirTEM1_XMC4_Sol_Stat_ECP: 2;
		uint32_t OptAirTEM2_XMC4_Sol_Stat_ECP: 2;
		uint32_t OptAirTEM3_XMC4_Sol_Stat_ECP: 2;
		uint32_t OptAirTEM4_XMC4_Sol_Stat_ECP: 2;
		uint32_t OptAirTEM5_XMC4_Sol_Stat_ECP: 2;
		uint32_t OptAirTEM6_XMC4_Sol_Stat_ECP: 2;

		uint32_t OptAirTEM7_XMC3_Sol_Stat_ECP: 2;
		uint32_t OptAirTEM8_XMC3_Sol_Stat_ECP: 2;
		uint32_t OptAirTEM9_XMC3_Sol_Stat_ECP: 2;

//		uint32_t : 0; //fill the other bits with the rest
	} values;
	uint32_t data_reg;
} ecpcan3_message_0_32;


typedef union
{
	struct
	{

		uint32_t OptAirTEM10_XMC3_Sol_Stat_ECP: 2;
		uint32_t OptAirTEM11_XMC3_Sol_Stat_ECP: 2;
		uint32_t OptAirTEM12_XMC3_Sol_Stat_ECP: 2;
		uint32_t OptAirTEM13_XMC3_Sol_Stat_ECP: 2;
		uint32_t OptAirTEM14_XMC3_Sol_Stat_ECP: 2;
		uint32_t OptAirTEM15_XMC3_Sol_Stat_ECP: 2;
		uint32_t OptAirTEM16_XMC3_Sol_Stat_ECP: 2;
		uint32_t OptAirTEM17_XMC3_Sol_Stat_ECP: 2;
		uint32_t OptAirTEM18_XMC3_Sol_Stat_ECP: 2;

		uint32_t : 0; //nothing in the most sig for this type
	} values;
	uint32_t data_reg;
} ecpcan3_message_32_64;

/*                                       
**define structure for sca_c16_ar_ID
*/
typedef union
{
	struct
	{
		uint32_t : 0; //nothing in the least sig for this type
	} values;
	uint32_t data_reg;
} sca_c16_ar_message_0_32;

typedef union
{
	struct
	{

		uint32_t :4;
		uint32_t DiffLkFA_Rq_SAM : 2;
	} values;
	uint32_t data_reg;
} sca_c16_ar_message_32_64;


/*
**define structure for sca_c23_ar_ID
*/
typedef union
{
	struct
	{
		uint32_t CRC_SG_SCA_C23_AR_Pkt : 8;
		uint32_t SQC_SG_SCA_C23_AR_Pkt : 4;
		uint32_t :4;
		uint32_t SuspDmpApplySol_Cmd_SCA : 2;
		uint32_t SuspDmpRaiseSol_Cmd_SCA : 2;
		uint32_t SuspDmpRelsSol_Cmd_SCA : 2;
		uint32_t PTO_3_Sol_Cmd_SCA : 2;
		uint32_t PTO_2_Sol_Cmd_SCA : 2; 
		uint32_t PTO_1_Sol_Cmd_SCA : 2;
		uint32_t KPinRelSol_Cmd_SCA : 2;
		uint32_t DiffLkRA3_Sol_Cmd_SCA : 2;
	} values;
	uint32_t data_reg;
} sca_c23_ar_message_0_32;

typedef union
{
	struct
	{

		uint32_t DiffLkRA2_Sol_Cmd_SCA : 2;
		uint32_t DiffLkRA1_Sol_Cmd_SCA : 2;
		uint32_t DiffLkIAR_Sol_Cmd_SCA : 2;
		uint32_t DiffLkIAR2_Sol_Cmd_SCA : 2;
		uint32_t AirSldFthWhlSol_Cmd_SCA : 2;
		uint32_t ActvLubMgmtSol_Cmd_SCA : 2;
		uint32_t BrkChkSol_Dmd_SCA : 2;
		uint32_t PTO_1_SolOff_Cmd_SCA : 2;
		uint32_t PTO_2_SolOff_Cmd_SCA : 2;
		uint32_t PTO_3_SolOff_Cmd_SCA : 2; 
		uint32_t OptAirSw1_Cmd_SCA	: 2;
		uint32_t OptAirSw2_Cmd_SCA	: 2;
		uint32_t WnchBrkSol_Cmd_SCA : 2;
		uint32_t TrlrHldSol_Cmd_SCA : 2;
		uint32_t SplitShaftEngg_Cmd : 2;
		uint32_t SplitShaftDisengg_Cmd :2;
	} values;
	uint32_t data_reg;
} sca_c23_ar_message_32_64;

/*                                       
**define structure for CGW_C1
*/
typedef union
{
	struct
	{
		uint32_t : 0; //fill the rest of the bits
	} values;
	uint32_t data_reg;
} cgw_c1_message_0_32;

typedef union
{
	struct
	{
		uint32_t odometer : 32;
	} values;
	uint32_t data_reg;
} cgw_c1_message_32_64;

/*
**define structure for sca_c2
*/
typedef union
{
	struct
	{
		uint32_t ing_sw : 4;
		uint32_t : 0; //fill the rest of the bits
	} values;
	uint32_t data_reg;
} sca_c2_message_0_32;

typedef union
{
	struct
	{
		uint32_t  : 0;
	} values;
	uint32_t data_reg;
} sca_c2_message_32_64;

/*
**define structure for xmc_c09_ar_ID
*/
typedef union
{
	struct
	{
		uint32_t CRS_SG_XMC_C09_Pkt : 8;
		uint32_t SQC_SG_XMC_C09_Pkt : 4;
		uint32_t : 0; //fill the rest of the bits
	} values;
	uint32_t data_reg;
} xmc_c09_ar_message_0_32;

typedef union
{
	struct
	{
		uint32_t : 0; //nothing in the most sig for this type
	} values;
	uint32_t data_reg;
} xmc_c09_ar_message_32_64;

/*
**define structure for xmc_c14_ID
*/
typedef union
{
	struct
	{
		uint32_t : 0; //fill the rest of the bits
	} values;
	uint32_t data_reg;
} xmc_c14_message_0_32;

typedef union
{
	struct
	{
		uint32_t : 4; //fill up to bit 36
		uint32_t TwoSpdAxleSol_Rear_Cmd_XMC: 2;
	} values;
	uint32_t data_reg;
} xmc_c14_message_32_64;

/*                                       
**define structure for xmc_c12_ar_ID
*/
typedef union
{
	struct
	{
		uint32_t : 10; //fill up to bit 10
		uint32_t LockStr8Sol_Cmd_XMC : 2;
		uint32_t TwoSpdAxleSol_Cmd_XMC : 2;
		uint32_t : 16; //fill up to bit 30
		uint32_t TGB_FA_Sol_Cmd_XMC : 2;
	} values;
	uint32_t data_reg;
} xmc_c12_message_0_32;

typedef union
{
	struct
	{
		uint32_t TGB_RA_Sol_Cmd_XMC : 2;
		uint32_t TGB_HiRngSol_Cmd_XMC : 2;
		uint32_t TGB_LoRngSol_Cmd_XMC : 2;
		uint32_t TGB_NeuRngSol_Cmd_XMC : 2;
		uint32_t LiftAxle1Sol_Cmd_XMC : 2;
		uint32_t LiftAxle2Sol_Cmd_XMC : 2;
		uint32_t LiftAxle3Sol_Cmd_XMC : 2;
		uint32_t LiftAxle4Sol_Cmd_XMC : 2;
		uint32_t AuxTxUndrDrvPrtSol_Cmd_XMC : 2;
		uint32_t AuxTxLoPrtSol_Cmd_XMC : 2;
		uint32_t AuxTxNeuPrtSol_Cmd_XMC : 2;
		uint32_t AuxTxOverDrvPrtSol_Cmd_XMC : 2;
		uint32_t AuxTxHiPrtSol_Cmd_XMC : 2;
		uint32_t SnowDoorSol_Rq : 2;
		uint32_t AirHrn_Cmd_XMC : 2;
		uint32_t : 0;
	} values;
	uint32_t data_reg;
} xmc_c12_message_32_64;


/*
**define structure for xmc_c15_ID
*/

typedef union
{
	struct
	{
		uint32_t : 26; //fill up to bit 26  2

		uint32_t 	OptAirTEM7_Sol_Cmd_XMC3 : 2;  //4
		uint32_t	OptAirTEM8_Sol_Cmd_XMC3 : 2;  //6
		uint32_t 	OptAirTEM9_Sol_Cmd_XMC3 : 2;  //8
		uint32_t 	OptAirTEM10_Sol_Cmd_XMC3 : 2;  //10
		uint32_t	OptAirTEM11_Sol_Cmd_XMC3 : 2;  //12
		uint32_t	OptAirTEM12_Sol_Cmd_XMC3 : 2;  //14
		uint32_t	OptAirTEM13_Sol_Cmd_XMC3 : 2;  //16
		uint32_t	OptAirTEM14_Sol_Cmd_XMC3 : 2;  //18
		uint32_t	OptAirTEM15_Sol_Cmd_XMC3 : 2;  //20
		uint32_t	OptAirTEM16_Sol_Cmd_XMC3 : 2;  //22
		uint32_t	OptAirTEM17_Sol_Cmd_XMC3 : 2;  //24
		uint32_t	OptAirTEM18_Sol_Cmd_XMC3 : 2;  //26

		uint32_t WrkBrk_Sol_Cmd_XMC: 2;   //28
	} values;
	uint32_t data_reg;
} xmc_c15_message_0_32;


typedef union
{
	struct
	{
		uint32_t : 0; //This half is unused for now
	} values;
	uint32_t data_reg;
} xmc_c15_message_32_64;


/*
**define structure for xmc3_c15_ID
*/

typedef union
{
	struct
	{
		uint32_t OptAirTEM1_Sol_Cmd_XMC3: 2;
		uint32_t OptAirTEM2_Sol_Cmd_XMC3: 2;
		uint32_t OptAirTEM3_Sol_Cmd_XMC3: 2;
		uint32_t OptAirTEM4_Sol_Cmd_XMC3: 2;
		uint32_t OptAirTEM5_Sol_Cmd_XMC3: 2;
		uint32_t OptAirTEM6_Sol_Cmd_XMC3: 2;
		uint32_t OptAirTEM7_Sol_Cmd_XMC3 : 2;  //14
		uint32_t OptAirTEM8_Sol_Cmd_XMC3 : 2;  //16
		uint32_t 	OptAirTEM9_Sol_Cmd_XMC3 : 2;  //18
		uint32_t 	OptAirTEM10_Sol_Cmd_XMC3 : 2;  //20
		uint32_t	OptAirTEM11_Sol_Cmd_XMC3 : 2;  //22
		uint32_t	OptAirTEM12_Sol_Cmd_XMC3 : 2;  //24
		uint32_t	OptAirTEM13_Sol_Cmd_XMC3 : 2;  //26
		uint32_t	OptAirTEM14_Sol_Cmd_XMC3 : 2;  //28
		uint32_t	OptAirTEM15_Sol_Cmd_XMC3 : 2;  //30
		uint32_t	OptAirTEM16_Sol_Cmd_XMC3 : 2;  //32

	} values;
	uint32_t data_reg;
} xmc3_c15_message_0_32;


typedef union
{
	struct
	{
		uint32_t	OptAirTEM17_Sol_Cmd_XMC3 : 2;  //24
		uint32_t	OptAirTEM18_Sol_Cmd_XMC3 : 2;  //26
		uint32_t : 0; //This half is unused for now
	} values;
	uint32_t data_reg;
} xmc3_c15_message_32_64;


/*
**define structure for xmc4_c15_ID
*/

typedef union
{
	struct
	{
		uint32_t OptAirTEM1_Sol_Cmd_XMC4: 2;
		uint32_t OptAirTEM2_Sol_Cmd_XMC4: 2;
		uint32_t OptAirTEM3_Sol_Cmd_XMC4: 2;
		uint32_t OptAirTEM4_Sol_Cmd_XMC4: 2;
		uint32_t OptAirTEM5_Sol_Cmd_XMC4: 2;
		uint32_t OptAirTEM6_Sol_Cmd_XMC4: 2;
	} values;
	uint32_t data_reg;
} xmc4_c15_message_0_32;


typedef union
{
	struct
	{
		uint32_t : 0; //This half is unused for now
	} values;
	uint32_t data_reg;
} xmc4_c15_message_32_64;


/*
 * define structure for NM_ECP and NM_APPL_NWT
 */


typedef union
{
	struct
	{
		uint32_t NM_Mode : 8;
		uint32_t NM_Successor : 8;
		uint32_t NM_Ud_Launch : 6;
		uint32_t NM_Sleep_Ack : 1;
		uint32_t NM_Sleep_Ind : 1;
		uint32_t NM_Ud_Srvv_Cv: 8;
	} values;
	uint32_t data_reg;
} nm_appl_nmt_message_0_32;

typedef union
{
	struct
	{
		uint32_t WakeupRsn : 8;
		uint32_t WakeupCnt_cv_ECP : 8;
		uint32_t : 8; //fill up to bit 48
		uint32_t Nw_Id: 8;
	} values;
	uint32_t data_reg;
} nm_appl_nmt_message_32_64;

/*                                       
**define structure for a can message
**
*/
typedef struct
{
	uint32_t messageID; //message ID (stores the type of message)
	struct
	{
		//each part of the data is a union of types, only 1 type can be stored
		union
		{
			ecp_cal_message_0_32 ecp_cal;
			sca_c2_message_0_32 sca_c2;
			ecpcan1_message_0_32 ecpcan1;
			ecpcan2_message_0_32 ecpcan2;
			ecpcan3_message_0_32 ecpcan3;
			sca_c16_ar_message_0_32 sca_c16_ar;
			sca_c23_ar_message_0_32 sca_c23_ar;
			xmc_c09_ar_message_0_32 xmc_c09_ar;
			xmc_c12_message_0_32 xmc_c12;
			xmc_c14_message_0_32 xmc_c14;
			xmc_c15_message_0_32 xmc_c15;
			xmc3_c15_message_0_32 xmc3_c15;
			xmc4_c15_message_0_32 xmc4_c15;
			nm_appl_nmt_message_0_32 nm_appl_nmt;
			cgw_c1_message_0_32 cgw_c1;
		} data0_32bits; //stores bits 0 - 32
		union
		{
			ecp_cal_message_32_64 ecp_cal;
			sca_c2_message_32_64 sca_c2;
			ecpcan1_message_32_64 ecpcan1;
			ecpcan2_message_32_64 ecpcan2;
			ecpcan3_message_32_64 ecpcan3;
			sca_c16_ar_message_32_64 sca_c16_ar;
			sca_c23_ar_message_32_64 sca_c23_ar;
			xmc_c09_ar_message_32_64 xmc_c09_ar;
			xmc_c12_message_32_64 xmc_c12;
			xmc_c14_message_32_64 xmc_c14;
			xmc_c15_message_32_64 xmc_c15;
			xmc3_c15_message_32_64 xmc3_c15;
			xmc4_c15_message_32_64 xmc4_c15;
			nm_appl_nmt_message_32_64 nm_appl_nmt;
			cgw_c1_message_32_64 cgw_c1;
		} data32_64bits; //stores bits 32 to 64
	} data; //stores the message data
} canMessageType;

canMessageType epc_c01,epc_c02,epc_c03;

typedef struct
{
	uint32_t physicalID;
	bool isActive;
} electronicControllerDef;

typedef struct
{
	controlTypeNames controlName;
	controlTypeNames ECPName;
//	valveCommand command;
} controlMappingVEPS;

/* Programmatic VEPSING Table:                  */
controlMappingVEPS solenoidIndexMap[NUM_Stat_Maps];

/*Function List*/

uint32_t physicalID; //physical local ID for the ECP
uint32_t functionalID; //Truck CAN network functional ID
electronicControllerDef ecp_ids[10]; //six total ECP controllers

//sends status to ECP
void CAN1_SendStatus(void * argument);
// sends UDS message to CAN1
int SendUdsMessageCAN1(const uint32_t arbitration_id, const uint8_t* data, const uint8_t size);


void CAN1_RecieveMessage(void * argument);

TaskHandle_t	can1_send;
TaskHandle_t	can1_rec;
TaskHandle_t	can2_rec;
TaskHandle_t	convert_acd;
TaskHandle_t	valve_tran;
TaskHandle_t	ECP_UDS1;
TaskHandle_t	istopSendChildTask;
TaskHandle_t	os_Watch;


#endif /* SOURCES_CAN1_H_ */
