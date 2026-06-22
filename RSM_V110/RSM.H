/*
|=============================================================
|   RSM.H   -   Defines for RSM.C
|
|=============================================================
*/


/*  Version numbers follow form of:  x.yy 
 |      x = major version:  0..9
 |      y = minor version: 00..99
 */
#define Version_Name   "Accuray Remote Safety Module"
#define Version_Major  0x01
#define Version_Minor  0x01   /* V1.10 */
#define Version_Year     4    /* base year 2000 */
#define Version_Month    5    /* Mar */
#define Version_Day     24
 

// *** Common Defines **
#if !defined(BYTE_DEF)
  typedef unsigned char BYTE;
  typedef unsigned int WORD;
  typedef unsigned long;
  #define BYTE_DEF
#endif  

#if !defined(min)
  #define MAX(a,b) ((a) > (b)) ? (a) : (b))
  #define MIN(a,b) ((a) < (b)) ? (a) : (b))
  #define RANGE_LMT(a, l, h) (((a) > (h)) ? (h) : (((a) < (l)) ? (l) : (a)))
#endif

#if !defined(LOWBYTE)
  #define LOWBYTE(word)   ((BYTE)( (word)&0xFF) )
  #define HIGHBYTE(word)  (LOWBYTE( (word)>>8 ) )
  #define DIM(x)          (sizeof(x) / sizeof(x[0]))
#endif

//  *** Global Values ***
//  These values are owned by RSM.C module and
//  are "extern" to other modules.
//
#if defined(RSM_C)
  #define  _EXTRN_            // inside RSM.C module
#else
  #define  _EXTRN_  extern    // all other modules
#endif


/*** Global Variables ***/
_EXTRN_ bit   ea_flg;           // holds copy of EA flag bit
_EXTRN_ WORD  timer;

_EXTRN_ bit   tbl_estop;        // 1= TM reports Table ESTOP condition
_EXTRN_ bit   sys_estop;        // 1= TM reports System ESTOP condition
_EXTRN_ bit   sw_rst_flg;       // 1=execute Software reset 

_EXTRN_ bit   moten;            // 1=MOTEN relay ON
_EXTRN_ bit   rme;              // 1=TM requests Remote Motion Enable ON
_EXTRN_ bit   ac1_men;          // 1=AC1 requests MEN (AC1 0.7)

/*  Port Usage   */
sbit   LED_D1    = P2^0;    /* P2.0 LED_D1 output (0=ON) */
#define  BLINK_LED_N   LED_D1  /* Blink 10x second */
sbit   LED_D2    = P2^1;    /* P2.1 LED_D2 output (0=ON) */
#define  MOTEN_LED_N   LED_D2  /* ON when Motion Enable active */

sbit   MOTEN_N   = P1^0;    /* P1.0 Moten output (0=relay on) */
sbit   P1_1      = P1^1;    /* P1.1 = spare output (TP12) */
#define  BLIP_TP12  P1_1
sbit   P1_2      = P1^2;    /* P1.2 = spare output (TP13) */
#define  BLIP_TP13  P1_2
sbit   P1_3      = P1^3;    /* P1.3 = spare output (TP14) */
#define  BLIP_TP14  P1_3
sbit   P1_4      = P1^4;    /* P1.4 = spare output (TP15) */
sbit   P1_5      = P1^5;    /* P1.5 = spare output (TP16) */
sbit   P1_6      = P1^6;    /* P1.6 = spare output (TP17) */
sbit   P1_7      = P1^7;    /* P1.7 = spare output (TP18) */

// *** RSM.C Prototypes ***
void init(void);
void delay(int dly);  
void do_sw_reset(void);

#undef  _EXTRN_
