/*
 * securityAccess.c
 *
 *  Created on: Jul 25, 2019
 *      Author: jcrannell-ash
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include "FreeRTOS.h"
#include "task.h"

#include "securityAccess.h"

/* Private Structures/Enums */
typedef enum
{
	ECU_POWER_UP,
	LOCKED_TIMER_ACTIVE,
	LOCKED_TIMER_INACTIVE,
	LOCKED_SEED_GENERATED,
	UNLOCKED,
}securityAccessStates_t;

/* Private function declarations */
int getKeyForumula1_DPRS2173(uint16_t seed, uint16_t a, uint16_t b, uint16_t c);
int getKeyForumula2_DPRS2174(uint16_t seed, uint16_t a, uint16_t b, uint16_t c);
int getKeyForumula3_DPRS2175(uint16_t seed, uint16_t a, uint16_t b, uint16_t c);

/* Private Variables */
securityAccessStates_t currentState = ECU_POWER_UP;
uint16_t currentSeed = 0xFFFF;
int powerOnTime= 0;

void securityAccess_Init()
{
	powerOnTime = xTaskGetTickCount();
}



//pdMS_TO_TICKS(60000)

/* API call to return a Seed
*
 * Function: flashloader_GetSeed
 * Input: 	none
 * Return: 	2 byte random number
 * Notes: a seed of zero indicates programming is unlocked
 */
uint16_t securityAccess_RequestSeed()
{
	srand(xTaskGetTickCount());
	uint16_t seed = rand()%(0x10000);
	/* The generated seed is not allowed to be either 0 or 0xFFFF.
	 * I decided to call the function recursively until the
	 * function generated an allowed value.
	 * I  don't feel comfortable doing this, but see no other
	 * easy way forward.
	 */
	if(seed == 0 || seed == 0xFFFF)
	{
		seed = securityAccess_RequestSeed();
	}
	currentSeed = seed;
	return seed;
}

/* API call to validate key
*
 * Function: flashloader_CheckKey
 * Input: 	key to be validated
 * Return: 	0 if valid, 1 if invalid
 * Notes:
 */
bool securityAccess_SendKey(uint16_t givenKey)
{
	uint16_t calculatedKey = getKeyForumula1_DPRS2173(currentSeed, SECURITY_KEY_A, SECURITY_KEY_B, SECURITY_KEY_C);
	if(givenKey == calculatedKey)
	{
		return true;
	}
	return false;
}

/* API call to see if flashloader is locked
*
 * Function: flashloader_isLocked
 * Input: 	none
 * Return: 	true if locked, false if unlocked
 * Notes:
 */
bool securityAccess_isLocked()
{
	if(currentState != UNLOCKED)
	{
		return true;
	}
	return false;
}

int getKeyForumula1_DPRS2173(uint16_t seed, uint16_t a, uint16_t b, uint16_t c)
{
	uint16_t key;
	key = ((a*seed)+c)%(0x10000);
	return key;
}


int getKeyForumula2_DPRS2174(uint16_t seed, uint16_t a, uint16_t b, uint16_t c)
{
	uint16_t key;
	key = ((a*seed*seed)+(b*seed)+c)%(0x10000);
	return key;
}

int getKeyForumula3_DPRS2175(uint16_t seed, uint16_t a, uint16_t b, uint16_t c)
{
	uint16_t key;
	key = (((seed<<a)+c)*b)%(0x10000);
	return key;
}

void securityAccess_StateMachine()
{

}
