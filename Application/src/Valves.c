/*
 * Valves.c
 *
 *
 notes :
 * This file includes code used to control the solenoid valves installed to the ECP base.
 *
 *
 */


#include "Valves.h"
#include "ECP_MASTER_DEFS.h"
#include "pwm_pal1.h"
#include "ftm_hw_access.h"
#include "ADC.h"
#include "CAN2.h"
#include "FreeRTOS.h"
#include "pin_mux.h"
#include "SEGGER_RTT.h"
#include "ConfigSettings.h"
#include "utilities.h"
#include "UDS_DTC.h"

#include "OsWatchDog.h"


//How different the valve current ADC readings can be before we throw an error
#define CURRENT_ERROR_DIF 500


/*--Variables--*/


/*--Prototypes--*/
void valveDirectionSet(ValveStateTypeDef ValveDir);


void startValveTransition(ValveIdTypeDef Valve, ValveStateTypeDef ValveDir);
void turnOnPWM(void);
void turnOffPWM(void);
void selectGPIOValve(uint32_t valveIndex);
void clearValvePins(void);
void endValveTransition(bool isEarlyEnd);
void clearValvesPWM(void);
bool AdcInputGood (uint32_t inputCurrent0, uint32_t inputCurrent1, uint32_t allowedError);
uint32_t valveCurrentAverage (void);
bool valveTest(void);
void ifChildSendState(int valveIndex);
volatile float Kp = KP_CLOSE;
volatile float Ki = KI;
volatile float Kd = KD_CLOSE;
volatile float Kf = KF;


/* Code */

/*
 * Function: valveInit
 * Input: 	none
 * Return: 	AppStatus - did funciton succeed?
 * Notes: 	Performs check on each solenoid
 */
void valveInit(void)
{
	//initialize the board pin defs
	valveIndexPinDefs[0].pinPointer = PTA;
	valveIndexPinDefs[0].selChannel = 11;
	valveIndexPinDefs[1].pinPointer = PTB;
	valveIndexPinDefs[1].selChannel = 4;
	valveIndexPinDefs[2].pinPointer = PTC;
	valveIndexPinDefs[2].selChannel = 3;
	valveIndexPinDefs[3].pinPointer = PTD;
	valveIndexPinDefs[3].selChannel = 7;
	valveIndexPinDefs[4].pinPointer = PTE;
	valveIndexPinDefs[4].selChannel = 10;
	valveIndexPinDefs[5].pinPointer = PTA;
	valveIndexPinDefs[5].selChannel = 1;

	uint8_t solenoidMap[SOLENOID_MAP_SIZE];
	ConfigSettings_GetSolenoidMap(solenoidMap);

	/*
	 ** intitialize/map all the valve states,
	 ** set up the valves from the VEPSING table
	 */
	for(uint32_t i = 0; i < TOT_NUM_SOLINOIDS; i++)
	{
		//for each in the VEPSING table check if this valve exists in the ECP
		valveCurrentStates[i].valveState = VALVE_UNKNOWN;
		valveCurrentStates[i].valveTransitionState = VALVE_IDLE;
		valveCurrentStates[i].controlName = solenoidMap[i];
	}

	//Initialize the Pin Defs
	bridgeDirA.pinPointer = PTB;
	bridgeDirA.selChannel = 5;
	bridgeDirB.pinPointer = PTC;
	bridgeDirB.selChannel = 2;
	bridgeCurrentSelect.pinPointer = PTD;
	bridgeCurrentSelect.selChannel = 5;



}


/*
 * Function: valveDirectionSet
 * Input: 	ValveStateTypeDef valve direction - open or closed
 * Return: 	AppStatus
 * Notes: 	Sets the two H-bridge pins to the correct direction
 */
void valveDirectionSet(ValveStateTypeDef ValveDir)
{

	clearPWMDirections();

	if(VALVE_OPEN == ValveDir)
	{
		//set pwm clockwise
		PINS_DRV_SetPins(bridgeDirB.pinPointer, 1 << bridgeDirB.selChannel);
		// Current senst direction set is correct by the clear function (should match DirA setting)
	}
	else if(VALVE_CLOSED == ValveDir)
	{
		//set pwm counter clockwise
		PINS_DRV_SetPins(bridgeDirA.pinPointer, 1 << bridgeDirA.selChannel);
		//Sets the current sense select pin to match direction
		PINS_DRV_SetPins(bridgeCurrentSelect.pinPointer, 1 << bridgeCurrentSelect.selChannel);

	}


}


/*
 * Function: pins clearPWMDirections
 * Input: 	none
 * Return: 	none
 * Notes: 	clear the pwm direction
 */
void clearPWMDirections()
{
	PINS_DRV_ClearPins(bridgeDirA.pinPointer, 1 << bridgeDirA.selChannel);
	PINS_DRV_ClearPins(bridgeDirB.pinPointer, 1 << bridgeDirB.selChannel);
	//clears the current sense direction pin
	PINS_DRV_ClearPins(bridgeCurrentSelect.pinPointer, 1 << bridgeCurrentSelect.selChannel);
}

/*
 * Function: valveTransition
 * Input: 	valve Index
 * Return: 	none
 * Notes: 	main Valve Transition Function (checks circuit, sets direction and starts
 *          valve transition phase) This is an RTOS task for setting a valve
 *			See valveStartParam in Valves.h for parameter passing structure
 */
void valveTransition(void * parameters)
{
	uint8_t	ValveCount = 0;
	ValveStateTypeDef ValveDir;
	ValveIdTypeDef Valve;


	for ( ;; )
	{

		if((!valveTransitionCheck.isTransitioning) && ( sleep_flag == AWAKE)) //make sure a valve is not currently transitioning
		{
			QueueHandle_t xQueue1;

			/* The queue handle is passed into this task as the task parameter. Cast the
    		void * parameter back to a queue handle. */

			xQueue1 = ( QueueHandle_t) parameters;

			valveStartParam valveMessage;
			//recieve the next valve message
			BaseType_t recieved = xQueueReceive( xQueue1, &valveMessage, pdMS_TO_TICKS(1) );
			if(recieved == pdPASS)
			{
				ValveDir = valveMessage.ValveDir;
				Valve = valveMessage.Valve;
			} else {
				ValveDir = valveCurrentStates[ValveCount].valveState;
				Valve = ValveCount;
				ValveCount++;
				if (ValveCount == 6) ValveCount=0;
			}

			//set the transition flags
			valveTransitionCheck.valveIndex = Valve;
			valveTransitionCheck.isTransitioning = true;


			//Run the valve test code
			if(valveTest())
			{


				valveDirectionSet(ValveDir);

				//Set the Kp and Kd values for the PID loop based on the
				if (ValveDir == VALVE_OPEN)
				{
					Kp = KP_OPEN;
					Kd = KD_OPEN;
				}
				else
				{
					Kp = KP_CLOSE;
					Kd = KD_CLOSE;
				}

				//This set the drive strength to %100 before we start driving the valve
				uint16_t driveStrength = 800;
				FTM_DRV_SetChnCountVal(FTM0, 0, (driveStrength));
				FTM_DRV_SetSoftwareTriggerCmd(FTM0, true);

				startValveTransition(Valve, ValveDir);



				//Because the valve will start at zero current int these values
				float pre_error = 0;
				float integral = 0;
				volatile float pidError = 0;
				volatile float derivative = 0;
				volatile float output = 0;
				volatile float modulation = 0;

				for(uint16_t valveTime = 0 ; valveTime<VALVE_HIT_TIME;valveTime++ )
				{
					uint32_t current0 = analogValues.CURRENT_VALUE0;
					uint32_t current1 = analogValues.CURRENT_VALUE1;

					float currentAvg = (current0+current1)/2;
					uint32_t batt0 = analogValues.BATT_VALUE0;
					uint32_t batt1 = analogValues.BATT_VALUE1;

					if (!AdcInputGood(batt0,batt1,CURRENT_ERROR_DIF))
					{
						//Throw an error that the ADC values don't match
					}
					float battAvg = ((batt0+batt1)/2);
					//1672 counts = ~9Volts
					//2958 counts = ~16volts


					//This is setting the modulation. 800 is the %100. 1639.311 is desired valve voltage(6.3v) * the ADC counts/ input voltage (183.28)
					modulation = (800 * ((1300)/battAvg));
					if (320 >= modulation )
					{
						//Voltage is very low set at max counts
						modulation = 320;
					}
					else if(modulation > 800)
					{
						//Voltage is very low, set to max modualtion value
						modulation = 800;
					}




					//Calculate P,I,D
					pidError = VALVE_DESIRED_CURRENT - currentAvg;

					//In case of error too small then stop integration
					if(abs(pidError) > EPSILON)
					{
						integral = integral + pidError*DT;
					}
					derivative = (pidError - pre_error)/DT;


					output = (Kp*pidError*((MAX_BATTERY_COUNT)/battAvg) + Ki*integral*((MAX_BATTERY_COUNT)/battAvg) + Kd*derivative + Kf*modulation);



					//Saturation Filter
					if(output > MAX)
					{
						output = MAX;
					}
					else if(output < MIN)
					{
						output = MIN;
					}
					//Update error
					pre_error = pidError;
					driveStrength = (uint16_t)output;

					FTM_DRV_SetChnCountVal(FTM0, 0, (driveStrength));
					FTM_DRV_SetSoftwareTriggerCmd(FTM0, true);
					vTaskDelay(1);
				}
				/*
				 ** delay the rest of this function till later
				 ** if the time has passed before a detected transition end,
				 ** then this will end the transition early
				 */
				//vTaskDelay(VALVE_HIT_TIME);
				endValveTransition(false);

				//a delay to help let the coil voltage drop safely
				vTaskDelay(6);

				clearValvePins();
				valveTest();

			}
			else
			{
				//The test failed, so set the transtion flag back so we don't get stuck
				valveTransitionCheck.isTransitioning = false;
			}

		}
		else
		{
			//a delay for when we are trying to go to sleep so we don't hang other tasks.
							vTaskDelay(7);

		}

		valveTranWatchCount = 0;


	}
}

/*
 * Function: setTestPWMModulation
 * Input: 	uint32_t modulation
 * Return: 	none
 * Notes: 	TODO : sets the PWM modulation value based off the current battery voltage
 */
void setTestPWMModulation(void)
{
	uint32_t batt0 = analogValues.BATT_VALUE0;
	uint32_t batt1 = analogValues.BATT_VALUE1;

	if (!AdcInputGood(batt0,batt1,CURRENT_ERROR_DIF))
	{
		//Throw an error that the ADC values don't match
	}
	uint32_t battAvg = ((batt0+batt1)/2);
	//1672 counts = ~9Volts
	//2958 counts = ~16volts

	int16_t modulation = (battAvg - 1650)/26.66;

	if ((113 > modulation) && (modulation  >0) )
	{
		FTM_DRV_SetChnCountVal(FTM0, 0, (113-modulation));
	}
	else if(modulation >= 113)
	{
		//This is an error...
		FTM_DRV_SetChnCountVal(FTM0, 0, 1);
	}
	else
	{
		FTM_DRV_SetChnCountVal(FTM0, 0, 113);
	}

	FTM_DRV_SetSoftwareTriggerCmd(FTM0, true);


}
/*
 * Function: setDrivePWMModulation
 * Input: 	uint32_t modulation
 * Return: 	none
 * Notes: 	TODO : sets the PWM modulation value based off the current battery voltage
 */
void setDrivePWMModulation(void)
{
	uint32_t batt0 = analogValues.BATT_VALUE0;
	uint32_t batt1 = analogValues.BATT_VALUE1;

	if (!AdcInputGood(batt0,batt1,CURRENT_ERROR_DIF))
	{
		//Throw an error that the ADC values don't match
	}
	uint32_t battAvg = ((batt0+batt1)/2);
	//1672 counts = ~9Volts
	//2958 counts = ~16volts
/*
	//the magic number here was calcualted based  the counts of ADC over the range, over the desired modulation values over the same range.
	//the truely desire fit is none linear, but this is a great aproximation and it just so happens to be pi...
	//this creates a small number which will be subtracted from the max value later
	int16_t modulation = (battAvg - 1675)/3.14;

	// modulation value of 800 is 100% duty cycle see pwm_pal1.c This is the Max desired duty cycle of the valve at low voltage)
	// Modulation greater than
	if ((550 > modulation) && (modulation  >0) )
	{

		FTM_DRV_SetChnCountVal(FTM0, 0, (800-modulation));
	}

	else if(modulation >= 550)
	{
		//This is an error... well over 18V input
		FTM_DRV_SetChnCountVal(FTM0, 0, 1);
	}
	else
	{
		FTM_DRV_SetChnCountVal(FTM0, 0, 800);
	}

	FTM_DRV_SetSoftwareTriggerCmd(FTM0, true);


	/*/
	//This is setting the modulation. 800 is the %100. 1639.311 is desired valve voltage(8.944) * the ADC counts/ input voltage (183.28)
	int16_t modulation = 800* (1639.311/battAvg);
	if ((500 <= modulation) && (modulation  <=800) )
	{

		FTM_DRV_SetChnCountVal(FTM0, 0, (modulation));
	}

	else if(modulation < 500)
	{
		//This is an error... over 18V input
		FTM_DRV_SetChnCountVal(FTM0, 0, 500);
	}
	else //modulation >800
	{
		FTM_DRV_SetChnCountVal(FTM0, 0, 800);
	}

	FTM_DRV_SetSoftwareTriggerCmd(FTM0, true);
//*/

}

/*
 * Function: startValveTransition
 * Input: 	valve Index
 * Return: 	none
 * Notes: 	starts a valve transition
 */
void startValveTransition(ValveIdTypeDef Valve, ValveStateTypeDef ValveDir)
{

	if(Valve != 0xff) //make sure we are given a valid valve index
	{

		uint32_t valveIndex = (uint32_t)Valve;

		selectGPIOValve(valveIndex); //select the valve to transition

		turnOnPWM();


		//update the current state of the transitioning solenoid

		if(ValveDir == VALVE_OPEN)
		{
			valveCurrentStates[valveIndex].valveTransitionState = VALVE_OPENING;
		}
		else if(ValveDir == VALVE_CLOSED)
		{
			valveCurrentStates[valveIndex].valveTransitionState = VALVE_CLOSING;
		}
	}
}

/*
 * Function: turnOnPWM
 * Input: 	void
 * Return: 	none
 * Notes: 	Turns on the PWM
 */
void turnOnPWM(void)
{
	//get the PWM channel ID
	uint8_t channelId = pwm_pal1Configs.pwmChannels[0].channel;
	//turn the pwm output on.
	FTM_DRV_EnablePwmChannelOutputs(FTM0,channelId);
}

/*
 * Function: clearValvesPWM
 * Input: 	void
 * Return: 	none
 * Notes: 	clears all the valve select pins (set low) and turns off the PWM
 */
void clearValvesPWM(void)
{
	clearValvePins();
	turnOffPWM();
}

/*
 * Function: turnOffPWM
 * Input: 	void
 * Return: 	none
 * Notes: 	Turns off the PWM
 */
void turnOffPWM(void)
{
	//get the PWM channel ID
	uint8_t channelId = pwm_pal1Configs.pwmChannels[0].channel;
	//turn the pwm output off
	FTM_DRV_DisablePwmChannelOutputs(FTM0,channelId);
}

/*
 * Function: selectGPIOValve
 * Input: 	valveIndex uint32_t
 * Return: 	none
 * Notes: 	selects a valve for switching
 */
void selectGPIOValve(uint32_t valveIndex)
{
	//first turn off (deselect) all the valves
	clearValvePins();
	//bounds check the valve index fits on the chip if above, must be none
	if(valveIndex<NUM_SOLINOIDS_CHIP)
	{
		//then select (turn on the input valve)valveIndexPinDefs[valveCurrentStates[i].valveIndex].selChannel
		uint32_t channelSel = valveIndexPinDefs[valveIndex].selChannel;
		GPIO_Type * pinPointer = valveIndexPinDefs[valveIndex].pinPointer;
		PINS_DRV_SetPins(pinPointer, 1 << channelSel);
	}
}

/*
 * Function: clearValvePins
 * Input: 	void
 * Return: 	none
 * Notes: 	clears the valve GPIO pins (sets all to low)
 */
void clearValvePins(void)
{
	uint32_t channelSel = 0;
	GPIO_Type * pinPointer = NULL;
	for(int i = 0; i < NUM_SOLINOIDS_CHIP; i++)
	{
		//if(valveCurrentStates[i].isActive)
		//{
		channelSel = valveIndexPinDefs[i].selChannel;
		pinPointer = valveIndexPinDefs[i].pinPointer;

		PINS_DRV_ClearPins(pinPointer, 1 << channelSel);
		//}
	}
}

/*
 * Function: EndValveTransition
 * Input: 	void
 * Return: 	none
 * Notes: 	sets the flags for valve transition off and turns off PWM
 */
void endValveTransition(bool isEarlyEnd)
{

	//Turn PWN off
	turnOffPWM();


	valveTransitionCheck.isTransitioning = false;
	uint32_t valveIndex = valveTransitionCheck.valveIndex;
	//update the current state of the transitioned solenoid
	if(valveIndex != 0xff)
	{
		if(isEarlyEnd)
		{
			//since the transition stage ended early valve is now in an unknown state Or maybe we should use Error state?
			valveCurrentStates[valveIndex].valveState = VALVE_UNKNOWN;
		}
		else
		{
			if(valveCurrentStates[valveIndex].valveTransitionState == VALVE_OPENING)
			{
				valveCurrentStates[valveIndex].valveState = VALVE_OPEN;
			}
			else if(valveCurrentStates[valveIndex].valveTransitionState == VALVE_CLOSING)
			{
				valveCurrentStates[valveIndex].valveState = VALVE_CLOSED;
			}
		}

		valveCurrentStates[valveIndex].valveTransitionState = VALVE_IDLE;

		// Am I a Child.....
		ifChildSendState(valveIndex);
	}
}

void ifChildSendState(int valveIndex)
{
	// Am I a Child.....
	WhoAmI = utillities_GetEcpBankId();
	if (WhoAmI == child1){
		CAN2_SendParentFromChild1Message(valveIndex , valveCurrentStates[valveIndex].valveState);
	}
	else if (WhoAmI == child2)
	{
		CAN2_SendParentFromChild2Message(valveIndex , valveCurrentStates[valveIndex].valveState);
	}
}


bool AdcInputGood (uint32_t inputCurrent0, uint32_t inputCurrent1, uint32_t allowedError)
{

	int32_t currentDif = (inputCurrent0-inputCurrent1);
	uint32_t difAbs = currentDif * ((currentDif>0)-(currentDif>0));
	if(allowedError <= difAbs)
	{
		return false;
	}
	return true;
}

uint32_t valveCurrentAverage (void)
{
	uint32_t current0 = analogValues.CURRENT_VALUE0;
	uint32_t current1 = analogValues.CURRENT_VALUE1;
	if (!AdcInputGood(current0,current1,CURRENT_ERROR_DIF))
	{
		//Throw an error that the ADC values don't match
	}
	return ((current0+current1)/2);

}

/*
 * Function: valveTest
 * Input: 	none
 * Return: 	none
 * Notes: 	Test all the valves to see there is any open or shorts
 */

bool valveTest(void)
{
	bool safeToDriveValve = true;
	//Set PWM to a Safely short setting
	turnOffPWM();
	FTM_DRV_SetChnCountVal(FTM0, 0, 113);
	FTM_DRV_SetSoftwareTriggerCmd(FTM0, true);
	clearValvePins();


	if(xSemaphoreTake(xAdcMutex, pdMS_TO_TICKS(100)))
	{
		//Used to help the field decay if a valve was switched just before this call
		vTaskDelay(2);
		read_adc_chx();

		//open test
		for(uint8_t v =0; v<= NUM_SOLINOIDS_CHIP; v++)
		{


			if(!(0==v))
			{
				selectGPIOValve(v-1);
			}
			valveDirectionSet(VALVE_OPEN);
			setTestPWMModulation();
			turnOnPWM();
			vTaskDelay(2);
			convertAdcChan();


			for(uint16_t t =0; t<0xffff; t++ )
			{
				if(is_adc_done())
					break;
			}
			read_adc_chx();
			//test for current
			valveIndexCurrentDef[v].open = valveCurrentAverage();

		}
		//close test

		clearValvePins();
		for(uint8_t v =0; v<= NUM_SOLINOIDS_CHIP; v++)
		{


			if(!(0==v))
			{
				selectGPIOValve(v-1);
			}

			valveDirectionSet(VALVE_CLOSED);
			turnOnPWM();
			vTaskDelay(2);
			convertAdcChan();

			for(uint16_t t =0; t<0xffff; t++ )
			{
				if(is_adc_done())
					break;
			}
			read_adc_chx();
			//test for current
			valveIndexCurrentDef[v].close = valveCurrentAverage();
		}

		turnOffPWM();
		clearValvePins();

		//Do a bunch of math to figure what we are todo with all these values
		//nominal values are 200counts for open and 160 for close...
		//an empty location usually reads 0 counts.
		if((valveIndexCurrentDef[0].open >= 30) || (valveIndexCurrentDef[0].close >= 30) )
		{
			//the board has a short causing a valve to be connected.
			boardTestStatus(false);
			safeToDriveValve = false;
			//Board is bad, so we need to take an average of all the present valves and see which one is the odd one out
			uint32_t openAverage = 0;
			uint32_t closeAverage = 0;
			uint8_t valveCount =0;
			bool failedDirectionIsOpen = false;
			if(valveIndexCurrentDef[0].open >= 30)
			{
				failedDirectionIsOpen = true;
			}
			else if (valveIndexCurrentDef[0].close >= 30)
			{
				failedDirectionIsOpen = false;
			}
			else
			{
				//A dual point failure has happened and we can't safely proceeded
				failedDirectionIsOpen = false;
			}
			//Find the number of valves and their average current
			for(uint8_t v =1; v<= NUM_SOLINOIDS_CHIP; v++)
			{
				if((valveIndexCurrentDef[v].open >= 30)&&(valveIndexCurrentDef[v].close >= 30))
				{
					valveIndexCurrentDef[v].present = true;

					openAverage = (openAverage + valveIndexCurrentDef[v].open);
					closeAverage = (closeAverage + valveIndexCurrentDef[v].close);

					valveCount++;
				}
				else
				{
					valveIndexCurrentDef[v].present = false;
				}

			}
			openAverage = openAverage/valveCount;
			closeAverage = closeAverage/valveCount;
			//now that we have the average and know what valves are in in place
			//find out which one is the damaged channel
			for(uint8_t v =1; v<= NUM_SOLINOIDS_CHIP; v++)
			{
				if (valveIndexCurrentDef[v].present == true)
				{
					int32_t compareCurrent=0;
					if(failedDirectionIsOpen == true)
					{
						compareCurrent= openAverage - valveIndexCurrentDef[v].open;
					}
					else
					{
						compareCurrent = closeAverage - valveIndexCurrentDef[v].close;
					}
					if(compareCurrent > FAILED_VALVE_THREASHOLD)
					{
						//found the Failed valve location! drive it to the desired state!
						if(valveCurrentStates[v-1].valveState <= VALVE_CLOSED)
						{
							//but only if it already has a valid state
							valveDirectionSet(valveCurrentStates[v-1].valveState);
							selectGPIOValve(v-1);
							FTM_DRV_SetChnCountVal(FTM0, 0, 562);
							FTM_DRV_SetSoftwareTriggerCmd(FTM0, true);
							turnOnPWM();
							vTaskDelay(100);
							turnOffPWM();
							clearValvePins();
						}
						else
						{
							//The valve does not have a valid state so we should not try to drive it
							valveCurrentStates[v-1].valveState = VALVE_ERR;
							ifChildSendState(v-1);
						}

					}
				}
			}
		}
		else
		{
			//board does not have fault
			boardTestStatus(true);
			//Board is fine, so test each valve
			for(uint8_t v =1; v<= NUM_SOLINOIDS_CHIP; v++)
			{

				bool hasValvePassed = true;
				//check if current was to high
				if((valveIndexCurrentDef[v].open >= 300) || (valveIndexCurrentDef[v].close >= 300) )
				{
					//This valve is pulling to much current
					hasValvePassed = false;
				}
				//Check if current was to low
				else if((valveIndexCurrentDef[v].open <= 50) || (valveIndexCurrentDef[v].close <= 50) )
				{
					//This valve is open/missing
					hasValvePassed = false;
				}
				else
				{
					//valve is normal
					hasValvePassed = true ;
				}
				//we subtract one as the ValveId starts at 0 while the Current reading starts at 1
				valveTestStatus(hasValvePassed, v-1);
			}
		}

		//give the mutex back
		xSemaphoreGive(xAdcMutex);

	}
	else
	{
		//Error getting ADC Mutex
	}
	if(safeToDriveValve == true)
	{
		//Set PWM back to normal strength
		//FTM_DRV_SetChnCountVal(FTM0, 0, 648);
		//FTM_DRV_SetSoftwareTriggerCmd(FTM0, true);
		setDrivePWMModulation();
	}
	else
	{
		FTM_DRV_SetChnCountVal(FTM0, 0, 113);
		FTM_DRV_SetSoftwareTriggerCmd(FTM0, true);
	}
	return safeToDriveValve;

}
