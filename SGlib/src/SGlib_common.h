/* **************************************************
   SGlib - C programming library for the SEGA SG-1000
   ( part of devkitSMS - github.com/sverx/devkitSMS )
   code: na_th_an, sverx
   ************************************************** */

#ifndef MAXSPRITES
#define MAXSPRITES      32
#endif

/* define VDPControlPort (SDCC z80 syntax) */
__sfr __at 0xBF VDPControlPort;
/* define VDPStatusPort */
__sfr __at 0xBF VDPStatusPort;
/* define VDPDataPort */
__sfr __at 0xBE VDPDataPort;

#ifdef TARGET_CV
/* define IOPort (CV joypad) */
__sfr __at 0xE0 IOPortL;
/* define IOPort (CV joypad) */
__sfr __at 0xE2 IOPortH;
/* define IOPort (CV joypad) */
__sfr __at 0xC0 IOPortCTRLmode0;
/* define IOPort (CV joypad) */
__sfr __at 0x80 IOPortCTRLmode1;
#else
/* define IOPort (SG joypad) */
__sfr __at 0xDC IOPortL;
/* define IOPort (SG joypad) */
__sfr __at 0xDD IOPortH;
#endif

#ifdef TARGET_CV
extern _Bool CV_VDP_op_pending;
extern _Bool CV_NMI_srv_pending;
#define VDP_SEMAPHORE_ON      __asm rst 0x10 __endasm
#define VDP_SEMAPHORE_OFF     __asm rst 0x08 __endasm
#else
#define VDP_SEMAPHORE_ON      __asm di __endasm
#define VDP_SEMAPHORE_OFF     __asm ei __endasm
#endif
