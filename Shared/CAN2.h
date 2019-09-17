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
// sends UDS message to CAN1
int SendUdsMessageCAN2(const uint32_t arbitration_id, const uint8_t* data, const uint8_t size);


/*Structure Defines*/

/* message name defines */


/*                                       
**define structure for a can message
**
*/

//sends status to ECP


#endif /* SOURCES_CAN1_H_ */
