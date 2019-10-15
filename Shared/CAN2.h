/*
 * CAN2.h
 *
 *      Author: R. Bailey
 */

#ifndef SOURCES_CAN2_H_
#define SOURCES_CAN2_H_

/*--Includes--*/
#include <ECP_MASTER_DEFS.h>
#include "CANMapping.h"
#include "canCom2.h"
#include "timers.h"


/*--Definitions--*/

#define	STATUS1_CYCLE_TIME			100			/*Cycle time in ms for the ECP status update*/

// IMI CAN messages from children
#define IMI_ID_00	0x10ffff00	//child 1
#define IMI_ID_01	0x10ffff01	//child 2

// IMI CAN messages to children
#define IMI_ID_04	0x10ffff04	//child 1
#define IMI_ID_05	0x10ffff05	//child 2

// Vanteon CAN messages from children
#define VAN_ID_00	0x1affff00
#define VAN_ID_01	0x1affff01
#define VAN_ID_02	0x1affff02
#define VAN_ID_03	0x1affff03
// Vanteon CAN messages to children
#define VAN_ID_04	0x1affff04
#define VAN_ID_05	0x1affff05
#define PARENT_BROADCAST_ID 0x1affff06
#define PARENT_CHILD1_ID 	0x1affff07
#define PARENT_CHILD2_ID 	0x1affff08
/*Function List*/

#define CAN_INST_2 1	/*CAN instance 1 (channel 1)*/
/* Definition of power modes indexes, as configured in Power Manager Component
 *  Refer to the Reference Manual for details about the power modes.
 */


/*--Public Prototypes--*/



//check if valid input
AppStatusTypeDef CAN2_Init(void);
void CAN2_Rec_Init(void);
void CAN2_RecieveMessage(void * argument);
void CAN2_SendChild1Message(uint8_t , uint8_t);
void CAN2_SendParentFromChild1Message(uint8_t ,uint8_t);


TaskHandle_t	can1_send;
TaskHandle_t	can1_rec;
TaskHandle_t	can2_rec;
TaskHandle_t	convert_acd;
TaskHandle_t	valve_tran;
TaskHandle_t	valve_state;
TaskHandle_t	ECP_UDS1;

/*Structure Defines*/

/* message name defines */


/*                                       
**define structure for a can message
**
*/

//sends status to ECP


#endif /* SOURCES_CAN1_H_ */
