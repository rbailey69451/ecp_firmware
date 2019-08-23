/*
 * testValves.c
 *
 *  Created on: Aug 9, 2019
 *      Author: vviswanathan
 */

#include "Valves.h"
#include "ECP_MASTER_DEFS.h"
#include "pwm_pal1.h"
#include "ftm_hw_access.h"
#include "ADC.h"
#include "FreeRTOS.h"
#include "pin_mux.h"
#include "EEPROM.h"
#include "unity.h"

void test_example(void)
{
    TEST_ASSERT_EQUAL(1,2);
    //TEST_IGNORE_MESSAGE("Implement Me")
}

/*
 * Function: test_valveDirectionSet
 * Description: unit test script for the function valveDirectionSet in Valves.c
 * Test Conditions: ValveDir == VALVE_OPEN, ValveDir == VALVE_CLOSED, ValveDir != (VALVE_OPEN || VALVE_CLOSED)
 * Result: 	PASS or FAIL
 * Notes: 	Sets the two H-bridge pins to the correct direction
 */
void test_valveDirectionSet(void)
{

}

int test_main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_example);
    return UNITY_END();
}


/*AppStatusTypeDef valveDirectionSet(ValveStateTypeDef ValveDir)
{
	AppStatusTypeDef AppStatus = APP_OK;
	clearPWMDirections();

	if(VALVE_OPEN == ValveDir)
	{
		//set pwm clockwise
		PINS_DRV_SetPins(bridgeDirB.pinPointer, 1 << bridgeDirB.selChannel);
	}
	else if(VALVE_CLOSED == ValveDir)
	{
		//set pwm counter clockwise
		PINS_DRV_SetPins(bridgeDirA.pinPointer, 1 << bridgeDirA.selChannel);
	}
	else
	{
		AppStatus = APP_BAD_INPUT;
	}

	return AppStatus;
}*/
