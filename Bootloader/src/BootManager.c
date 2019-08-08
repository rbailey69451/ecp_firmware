/*
 * BootManager.c
 *
 *  Created on: Aug 7, 2019
 *      Author: jcrannell-ash
 */

#include "stdbool.h"
#include "S32K144.h"
#include "status.h"
#include "ECP_UDS.h"
#include "EEPROM.h"

#define APP_START_ADDRESS 0x00040000

bool isProgrammingRequestSet();
bool isApplicationValid();
void JumpToUserApplication(unsigned int userSP, unsigned int userStartup);

int BootManager_main()
{
	if(false == isProgrammingRequestSet())
	{
		if(true == isApplicationValid())
		{
			JumpToUserApplication(*((uint32_t*)APP_START_ADDRESS), *((uint32_t*)(APP_START_ADDRESS + 4)));
			while(1)
			{
				//Should never get here, the bootmanager
				//should have jumped to the application
			}
		}
	}
	return STATUS_SUCCESS;
}

bool isProgrammingRequestSet()
{
	bool ret = false;
	if(ProgrammingSession == EEPROM_GetSessionControl())
	{
		ret = true;
	}
	return ret;
}

bool isApplicationValid()
{
	bool ret = false;
	if(EEPROM_GetLogicalBlock1_StatusInformation())
	{
		ret = true;
	}
	return ret;
}

/**
 * Used to jump to the entry point of the user application
 * The Vector table of the user application must be located at 0x1000
 *
 * */
void JumpToUserApplication(unsigned int userSP, unsigned int userStartup)
{
	/* Set up stack pointer */
	__asm("msr msp, r0");
	__asm("msr psp, r0");

	/* Relocate vector table */
	S32_SCB->VTOR = (uint32_t)APP_START_ADDRESS;

	/* Jump to application PC (r1) */
	__asm("mov pc, r1");
}

