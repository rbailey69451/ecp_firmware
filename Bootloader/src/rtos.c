/**********************************************************************************
 *
 * Edited by R. Bailey
 * 3/21/19
 * 3/29/19	removed test code and vestigial remains of example code
 *
 *
**********************************************************************************/


/* Kernel includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "timers.h"
#include "UdsFlashProgramming.h"

/* SDK includes. */
#include "interrupt_manager.h"
#include "clock_manager.h"
#include "clockMan1.h"
#include "pin_mux.h"
#include "pwrMan1.h"
#include "EEPROM.h"

//Specific to the ECP project
#include "BoardDefines.h"
#include "CAN1.h"
#include "CANMapping.h"
#include "flexcan_driver.h"
#include "ECP_UDS.h"
#include "pFlashStorage.h"
#include "BootManager.h"
#include "securityAccess.h"

/*** VANTEON ADDED TEST CODE ****/
void TestTask_main(void * argument);
/*** End VANTEON ADDED TEST CODE ****/


/* The number of items the queue can hold.  This is 1 as the receive task
will remove items as they are added, meaning the send task should always find
the queue empty. */
#define mainQUEUE_LENGTH					( 20 )

/*
 * Global variables - task handles
 */

TaskHandle_t	can1_send = NULL;
TaskHandle_t	can1_rec = NULL;
TaskHandle_t	UdsFlashProgram = NULL;
TaskHandle_t	ECP_UDS1 = NULL;

uint8_t sleep_flag;

/*Store data into PFLASH*/
const pFLashData_t pFlashData __attribute__((section(".flash_buffer"))) =
{
	.dataStruct =
	{
			.VersionNumber = 0x12
	}
};

/**********************************************************************************************
 	 	 	 	 	 	 	 	 NXP Hardware set up

***********************************************************************************************/
static void prvSetupHardware( void );

/*-----------------------------------------------------------*/

/* The queue used by both tasks. */

static QueueHandle_t xQueue1 = NULL;


/*-----------------------------------------------------------*/
/**********************************************************************************************
 	 	 	 	 	 	 	 	 Queue Set up /Chris Nee 2/1/19

 	 	 	 	 	 	 	 This needs some work but this structures the queue

***********************************************************************************************/

void rtos_start( void )
{
	int ret;
	/******************************************************
	 *     Initialization required for BootManager        *
	 ******************************************************/

	/* Configure the NVIC, LED outputs and button inputs. */
	prvSetupHardware();
	/* Init EEPROM */
	ret = EEPROM_init();
	if(ret != STATUS_SUCCESS)
	{
		while(1)
		{
			//The size of EEPROM does not match
		}
	}










#include "bigd.h"


	  BIGD sig, PublicKey, moduleSize, result, temp, tempMath;
	  /* Create new BIGD objects */
	  sig = bdNew();
	  PublicKey = bdNew();
	  tempMath = bdNew();
	  moduleSize = bdNew();
	  result  = bdNew();

	  bdConvFromHex(tempMath, "2");
	  bdPower(moduleSize,tempMath,1023);

	  /* Signature */
	  bdConvFromHex(sig, "b78f77ae5afafb0725b8cc85db9469de0854733dde8e7de4ac0142a19e3d7405bcd106dd47be9f6b6510c47fed114983c0cd3a02eb080dfc1f191f7578e3a9d3dacfda34b2567df214f4f3e364e5efb7ac26e955e533118333d9c797a11b6da7556ff22a2a496604cd73a5b002595bbe60f312acc5e033e6aa5fea119332a4fc");
	  /* Public key */
	  bdConvFromHex(PublicKey, "d94d889e88853dd89769a18015a0a2e6bf82bf356fe14f251fb4f5e2df0d9f9a94a68a30c428b39e3362fb3779a497eceaea37100f264d7fb9fb1a97fbf621133de55fdcb9b1ad0d7a31b379216d79252f5c527b9bc63d83d4ecf4d1d45cbf843e8474babc655e9bb6799cba77a47eafa838296474afc24beb9c825b73ebf549");


	  bdModSquare(tempMath, sig, moduleSize);
	  for(int i = 0; i < 7;i++)
	  {
		  bdModSquare(result, tempMath, moduleSize);
		  bdModSquare(tempMath, result, moduleSize);
		  //bdSquare_s(result, tempMath);
		  //bdModulo_s(tempMath,result,moduleSize);
	  }
	  bdModMult(result,tempMath,sig,moduleSize);

	  /* Display the result in hex and decimal */
	  bdPrintHex("0x", result, "\n");

	  /* Free all objects we made */
	  bdFree(&result);
















	/******************************************************
	 *                   Run BootManager                  *
	 ******************************************************/
	//TODO: Un-comment this code.
	//For debug purposes, we are commenting out this code so the application will not boot.
	//BootManager_main();

	/******************************************************
	 *     Initialization required for FlashLoader        *
	 ******************************************************/
    CAN1_Init();
    initVEPS();
    pFlashStorage_init();
    securityAccess_Init(); //Requires EEPROM
    ret = UDS_init();
    if(ret != STATUS_SUCCESS)
	{
		while(1)
		{
			//Sempharore not able to be created
		}
	}
    isotpInit(); //Must call UDS_init first!

	sleep_flag=AWAKE;
    /* set up power mode initialization */
    POWER_SYS_Init(&powerConfigsArr, POWER_MANAGER_CONFIG_CNT, &powerStaticCallbacksConfigsArr, POWER_MANAGER_CALLBACK_CNT);

    /******************************************************
	 *                   Initialize Tasks                 *
	 ******************************************************/
	xTaskCreate(CAN1_SendStatus, "CAN1_SendStatus", 256, NULL, 2, &can1_send);
	xTaskCreate(UdsFlashProgramming_main, "Flash programming Main Task", 256, NULL, 2, &UdsFlashProgram);
	xTaskCreate(CAN1_RecieveMessage, "CAN receive Task", 256, ( void * ) xQueue1, 2, &can1_rec);
	xTaskCreate(IMI_UDS, "ECP UDS task", 256, NULL, 2, &ECP_UDS1);
	//TODO: This task is a vanton debugging task
	xTaskCreate(TestTask_main, "Test task Task", 256, NULL, 2, NULL);

    /******************************************************
	 *              Start Freertos & Tasks                *
	 ******************************************************/
	vTaskStartScheduler();

	/* If all is well, the scheduler will now be running, and the following line
	will never be reached.  If the following line does execute, then there was
	insufficient FreeRTOS heap memory available for the idle and/or timer tasks
	to be created.  See the memory management section on the FreeRTOS web site
	for more details. */
	for( ;; );
}
/*-----------------------------------------------------------*/




static void prvSetupHardware( void )
{

    /* Initialize and configure clocks
     *  -   Setup system clocks, dividers
     *  -   see clock manager component for more details
     */
    CLOCK_SYS_Init(g_clockManConfigsArr, CLOCK_MANAGER_CONFIG_CNT,
                   g_clockManCallbacksArr, CLOCK_MANAGER_CALLBACK_CNT);
    CLOCK_SYS_UpdateConfiguration(0U, CLOCK_MANAGER_POLICY_FORCIBLE);

    //boardSetup();
    /* Initialize pins
     *  -   Init FlexCAN, LPSPI and GPIO pins
     *  -   See PinSettings component for more info
     */
    PINS_DRV_Init(NUM_OF_CONFIGURED_PINS, g_pin_mux_InitConfigArr);



}
/*-----------------------------------------------------------*/

void vApplicationMallocFailedHook( void )
{
	/* Called if a call to pvPortMalloc() fails because there is insufficient
	free memory available in the FreeRTOS heap.  pvPortMalloc() is called
	internally by FreeRTOS API functions that create tasks, queues, software
	timers, and semaphores.  The size of the FreeRTOS heap is set by the
	configTOTAL_HEAP_SIZE configuration constant in FreeRTOSConfig.h. */
	taskDISABLE_INTERRUPTS();
	for( ;; );
}
/*-----------------------------------------------------------*/

void vApplicationStackOverflowHook( TaskHandle_t pxTask, char *pcTaskName )
{
	( void ) pcTaskName;
	( void ) pxTask;

	/* Run time stack overflow checking is performed if
	configCHECK_FOR_STACK_OVERFLOW is defined to 1 or 2.  This hook
	function is called if a stack overflow is detected. */
	taskDISABLE_INTERRUPTS();
	for( ;; );
}
/*-----------------------------------------------------------*/

void vApplicationIdleHook( void )
{
    volatile size_t xFreeHeapSpace;

	/* This function is called on each cycle of the idle task.  In this case it
	does nothing useful, other than report the amount of FreeRTOS heap that
	remains unallocated. */
	xFreeHeapSpace = xPortGetFreeHeapSize();

	if(sleep_flag == GO_TO_SLEEP)
	{
		sleep_flag=SLEEPING;
		GoToSleep();

//Once the interrupt is received, the processor wakes up and returns from the above call.
//	We verify that the processor is running in the correct power mode by setting the system to "RUN"
		retV = POWER_SYS_SetMode(RUN, POWER_MANAGER_POLICY_AGREEMENT);

// Kill the interrupt  - getting ready to reinstall the CAN device
		PINS_DRV_SetPinIntSel(PORTE, 4, PORT_DMA_INT_DISABLED);
		INT_SYS_DisableIRQ(PORTE_IRQn);
		PINS_DRV_ClearPortIntFlagCmd(PORTE);


// enable and initialize the CAN interface
		MCALstatus = FLEXCAN_DRV_Init(CAN_INST_1, &canCom1_State, &canCom1_InitConfig0);
		CAN1_Rec_Init();

// and finally resume the receive CAN task
		taskENTER_CRITICAL();
//		vTaskResume(can1_send);
		vTaskResume(can1_rec);

		taskEXIT_CRITICAL();
	}

	if( xFreeHeapSpace > 100 )
	{
		/* By now, the kernel has allocated everything it is going to, so
		if there is a lot of heap remaining unallocated then
		the value of configTOTAL_HEAP_SIZE in FreeRTOSConfig.h can be
		reduced accordingly. */
	}

}
/*-----------------------------------------------------------*/

/* The Blinky build configuration does not include run time stats gathering,
however, the Full and Blinky build configurations share a FreeRTOSConfig.h
file.  Therefore, dummy run time stats functions need to be defined to keep the
linker happy. */
void vMainConfigureTimerForRunTimeStats( void ) {}
unsigned long ulMainGetRunTimeCounterValue( void ) { return 0UL; }

/* A tick hook is used by the "Full" build configuration.  The Full and blinky
build configurations share a FreeRTOSConfig.h header file, so this simple build
configuration also has to define a tick hook - even though it does not actually
use it for anything. */
void vApplicationTickHook( void ) {}

/*-----------------------------------------------------------*/
