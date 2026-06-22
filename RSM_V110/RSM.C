/*  5/24/04
|========================================================================
|
|  RSM.C - Accuray Remote Safety Module (
|
|  This program implements the logic required for the Remote Safety
|  Module.  This Module is part of the Accuray Table Module and is
|  responsible for turning the Remote Enable relay on or off as
|  required as function of the CAN bus messages.
|
|  The idea is to provide an independant processor whose sole
|  responsibility is to handle the safety logic.   This adds
|  additional safety, allowing for the rare possibility that the
|  TM module might hangup somehow and this unit would then 
|  stop power.
|
|  This runs on proto PCB: 168-93-036A.
|
|  Created:   2/28/03   S. Taylor
|
|  Tools:
|     Keil C-compiler, Cygnal IDE
|
|  Routines included in this module:
|
|   MAIN()  - main task loop
|   INIT() - system initialization
|   TIMER0_ISR()  -  Timer 0 interrupt service routine
|   DELAY() -  delay 10msec x N 
|=========================================================================
*/

// #include <stdio.h>       // printf...
#include <ctype.h>       // toupper...
#include "regf040.h"	 // SFR declarations
#include "rsm_can.h"     // CAN.C defines


#define RSM_C            // We are inside RSM.C
#include "rsm.h"         // global defines

//  *** Global Values ***
WORD  timer;
bit  blink_flag;   /* when to toggle blink LED */
bit  old_tbl_estop;   
bit  old_sys_estop;   

// *** Local Prototypes ***
void init(void);
void delay(int dly);  


/*
|-------------------------------------------
|     MAIN 
|-------------------------------------------
*/
void main (void) {

    init();

    MOTEN_N = 1;  /* relay OFF */

    // Leave all LED's on for 200msec (CAN LEDs handled in CAN init) 

    BLINK_LED_N = 0;
    MOTEN_LED_N = 0;
    delay(20);       
    BLINK_LED_N = 1;
    MOTEN_LED_N = 1;


    while(1){
        /* every 250msec */
        if(blink_flag){
            BLINK_LED_N = !BLINK_LED_N;   // toggle LED on/off 
            blink_flag = 0;
        }

        can_update();   /* update CAN task */

        /* Control MOTEN Relay here 
        |
        |  These conditions must be valid for Relay to be
        |  enabled:
        |
        |  1)  TM1 and TM2 comm must be OK
        |  2)  TM1 doesn't report either
        |         System Estop [TM1 3.5 SES]
        |         Table Estop  [TM1 6.6 TES]
        |  3)  TM2 requests Remote enable:
        |         TM2 4.6 = RME (1=enable)
        |         (note: RME is simply the state of a flip-flop which is
        |          set/cleared by AC2, cmd 6 in TM)
        |  4)  AC1 reports MEN (AC1 0.7)
        */
        if(can_rx2_ok && can_rx3_ok
          && !tbl_estop  && !sys_estop
          && ac1_men
          && rme){
            if(!moten){
//                printf("\nRemote Moten ON");
                moten = 1;
            }
            MOTEN_N = 0;  /* relay = ON */
            MOTEN_LED_N = 0;   /* LED = ON */
        }
        else {
            if(moten){
//                printf("\nRemote Moten OFF");
                moten = 0;
            }
            MOTEN_N = 1;      /* Relay = OFF */
            MOTEN_LED_N = 1;   /* LED = OFF */
        }
    }
}


/*
|------------------------------------------------------------
|   INIT() - system initialization
|
|   This routine is called once immediately after wakeup to
|   initialize the processor and all required routines.
|
|------------------------------------------------------------
*/
void init(void){
    int n;

    // disable watchdog timer
    WDTCN = 0xDE;
    WDTCN = 0xAD;

    // Disable all interrupts
    IE = 0x00;          /* EA = 0 */
    EIE1 = 0x00; 
    EIE2 = 0x00;
    IP = 0x00;           /* all low priority */
    EIP1 = 0x00;
    EIP2 = 0x00;

    SFRPAGE = CONFIG_PAGE;        //Port SFR's on Configuration page (0F)

    //  Configure I/O pins

    P0 = 0xFF;        // P0 outputs high (or input)
    P0MDOUT = 0x00;   // 1:push-pull outputs:  none
                      // 0:open-drain/inputs:  all
    
    P1 = 0xFF;        // outputs high (or don't care)
    P1MDIN = 0xFF;    // 1:digital I/O:  all
                      // 0:analog input: none
    P1MDOUT = 0xFF;   // 1:push-pull outputs: all
                      // 0:open-drain/inputs: none

    P2 = 0xFF;        // outputs high (or don't care)
    P2MDIN = 0xFF;    // 1:digital I/O: all
                      // 0:analog input: none
    P2MDOUT = 0x03;   // 1:push-pull outputs: P2.1-P2.0 (LEDs)
                      // 0:open-drain/input: P2.7-P2.2 (not connected)

    P3 = 0xFF;        // outputs high (or don't care)
    P3MDIN = 0xFF;    // 1:digital I/O: all
                      // 0:analog input: none
    P3MDOUT = 0x00;   // 1:push-pull outputs: none
                      // 0:open-drain/input: all


    //   Setup I/O pins and crossbar assignments
    //   Note: all simple I/O except UART0
    XBR0 = 0x00;      // none
    XBR1 = 0x00;      // none
    XBR3 = 0x80;      // Configure CAN TX pin (CTX) as push-pull (digital output)
    // Enable Crossbar
    XBR2 = 0x40;      // weakpullups enabled, XBARE
    
    //  disable External data bus
    SFRPAGE = EMI0_PAGE;   // External Memory Interface page (0)
    EMI0CF = 0x00;         // disabled

    //  Configure and switch to Crystal Oscillator
    SFRPAGE = CONFIG_PAGE;          // switch to config page to config oscillator
    OSCXCN = 0x67;                  // start external oscillator; 24.0 MHz Crystal
    for (n=0; n<255; n++);          // delay about 1ms  
    while ((OSCXCN & 0x80) == 0);   // wait for OSC to stabilize
    CLKSEL |= 0x01;                 // switch to external oscillator

    /* Setup Time Based Interrupt
     |    10msec 
     |    Timer 0 in 16-bit mode 1
     |    clk=sysclk/4
     |    reload = 65536-[(24000000/4)*10e-3] = 65536-60000=5536
     */
    SFRPAGE = TIMER01_PAGE;   /* 0 */
    CKCON = 0x11; // Timer1.clk=sysclk, timer0.clk=sysclk/4
    TMOD = 0x21;  // Timer1=8-bit autoreload (mode2)
                  // Timer0=16-bit timer (mode1)
    TL0 = TH0 = 0xFF;  // immediate reload 
    TR0 = 1;      // start timer 0
    ET0 = 1;      // Enable Timer 0 Interrupt

    EA = 1;  
    can_init();      /* init CAN routines */

}


/*
|-------------------------------------------------------------------------
|  TIMER0_ISR()  -  Timer 0 interrupt service routine
|
|  This routine is called every 10msec as a result of Timer0 overflow.
|
|   
|-------------------------------------------------------------------------
*/
void Timer0_ISR (void) interrupt 1
{
    static BYTE  sec_scaler;

    BLIP_TP12 = 1;   /* blip */

    TR0 = 0;    /* stop timer 0 */
    TH0 = HIGHBYTE(5536);  /* 10msec */
    TL0 = LOWBYTE(5536);
    TR0 = 1;   /* start timer 0 */

    timer++;   /* global tick timer */

    /* increment 1/4 second timer */
    sec_scaler++;
    if(sec_scaler >= 25){  /* every 250msec */
        sec_scaler = 0;
        blink_flag = 1; 
    }

    // handle CAN timer task
    can_tmr_task();

    BLIP_TP12 = 0;   /* blip */

}



/*
|---------------------------------------
|   DELAY() -  delay 10msec x N 
|---------------------------------------
*/
void delay(int dly)  
{
    int stime;
    
    stime = timer;
    while(timer - stime < dly){ }; 
}


/* end RSM.C */

