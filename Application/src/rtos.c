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

/* SDK includes. */
#include "interrupt_manager.h"
#include "clock_manager.h"
#include "clockMan1.h"
#include "pin_mux.h"
#include "pwrMan1.h"
#include "pwm_pal1.h"

//Specific to the ECP project

#include "BoardDefines.h"
#include "CAN1.h"
#include "ADC.h"
#include "CANMapping.h"
#include "flexcan_driver.h"
#include "Valves.h"
//#include "CAN2.h"
#include "pwm_pal.h"
#include "ECP_UDS.h"
#include "EEPROM.h"
#include "pFlashStorage.h"

#include "SEGGER_SYSVIEW.h"



/* The number of items the queue can hold.  This is 1 as the receive task
will remove items as they are added, meaning the send task should always find
the queue empty. */
#define mainQUEUE_LENGTH					( 20 )
#define VER

/*
 * Global variables - task handles
 */

TaskHandle_t	can1_send = NULL;
TaskHandle_t	can1_rec = NULL;
TaskHandle_t	convert_acd = NULL;
TaskHandle_t	valve_tran = NULL;
TaskHandle_t	valve_state = NULL;
TaskHandle_t	ECP_UDS1 = NULL;

uint8_t sleep_flag = GO_TO_SLEEP;

/*Store data into PFLASH*/
const pFLashData_t pFlashData __attribute__((section(".flash_buffer"))) =
{
	.dataStruct =
	{
			.VersionNumber = 0x03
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
	uint32_t	ddd;
	/* Configure the NVIC, LED outputs and button inputs. */
	prvSetupHardware();
    // setup segger rtt here so we can have debug output & tracing early on
	SEGGER_SYSVIEW_Conf();
    CAN1_Init();
    ADC_init();
    initVEPS();
    valveInit();




/*
 * set up power mode initialization
 */
    POWER_SYS_Init(&powerConfigsArr, POWER_MANAGER_CONFIG_CNT, &powerStaticCallbacksConfigsArr, POWER_MANAGER_CALLBACK_CNT);

    int ret = EEPROM_init();
	if(ret != STATUS_SUCCESS)
	{
		while(1)
		{
		//Major error with EEPROM
		}
	}
    pFlashStorage_init();
    ret = UDS_init();
    if(ret != STATUS_SUCCESS)
	{
		while(1)
		{
			//Sempharore not able to be created
		}
	}
    isotpInit(); //Must call UDS_init first!l



	/*
	** Create a  queue. Currently used store a message struct.
	*/
    valveStartParam uuu;
    ddd=sizeof(valveStartParam);

	xQueue1 = xQueueCreate( mainQUEUE_LENGTH, sizeof(valveStartParam) );

/*          start the can sends status task                                     */
	xTaskCreate(CAN1_SendStatus, "CAN1_SendStatus", 256, NULL, 2, &can1_send);
	SEGGER_SYSVIEW_OnTaskCreate(&CAN1_SendStatus);

/*          start the ADC task                                     */
	xTaskCreate(runADC_convert, "runADC_convert", 256, NULL, 2, &convert_acd);
	SEGGER_SYSVIEW_OnTaskCreate(&runADC_convert);
/*															       */

	xTaskCreate(CAN1_RecieveMessage, "CAN receive Task", 256, ( void * ) xQueue1, 2, &can1_rec);
	SEGGER_SYSVIEW_OnTaskCreate(&CAN1_RecieveMessage);

	/* start the Valve task
	** pass the Valve queue as a parameter into this task
	*/
	xTaskCreate(valveTransition, "valve Transit Task", 256, ( void * ) xQueue1, 2, &valve_tran);
	SEGGER_SYSVIEW_OnTaskCreate(&valveTransition);
	/*			start the Valve transition monitoring task             */
	xTaskCreate(checkForValveStateChange, "valve Transition Monitor", 256, NULL, 2, &valve_state);
	SEGGER_SYSVIEW_OnTaskCreate(&checkForValveStateChange);
	/*			start the Valve transition monitoring task             */
	xTaskCreate(IMI_UDS, "ECP UDS task", 256, NULL, 2, &ECP_UDS1);
	SEGGER_SYSVIEW_OnTaskCreate(&IMI_UDS);
	SEGGER_SYSVIEW_SendTaskList();




	/* Start the tasks and timer running. */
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



    //Setup the PWM This is being used for testing
    PWM_Init(&pwm_pal1Instance,&pwm_pal1Configs);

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
	SEGGER_SYSVIEW_OnIdle();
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
		//Turn the systick back on so RTOS does stuff

		/* Configure SysTick to interrupt at the requested rate. */
			S32_SysTick->RVR = ( configCPU_CLOCK_HZ / configTICK_RATE_HZ ) - 1UL;
			S32_SysTick->CSR = ( ( 1UL << 2UL ) | ( 1UL << 1UL ) | ( 1UL << 0UL ) );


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
