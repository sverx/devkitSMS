/* **************************************************
   SGlib - C programming library for the SEGA SG-1000
   ( part of devkitSMS - github.com/sverx/devkitSMS )
   code: na_th_an, sverx
   ************************************************** */

#include "SGlib.h"
#include "SGlib_common.h"
#include <stdbool.h>

/* the VDP registers initialization value */
const unsigned char VDPReg_init
#ifdef SMSVDP_SUPPORT
[11]
#else
[8]
#endif
  ={
  0x02, // reg0: 'Graphics II' video mode
  0xa0, // reg1: 16 KiB VRAM, screen off, VBlank IRQ active, 8×8 sprites (not zoomed)
  0x06, // reg2: PN bits 13-10 = 0 1 1 0         (address = $1800)
  0xff, // reg3: CT bits 13-7  = 1 x x x x x x x (address = $2000)
  0x03, // reg4: PG bits 13-11 = 0 x x           (address = $0000)
  0x36, // reg5: SA bits 13-7  = 0 1 1 0 1 1 0   (address = $1B00)
  0x07, // reg6: SG bits 13-11 = 1 1 1           (address = $3800)
  0x01  // reg7: black backdrop
#ifdef SMSVDP_SUPPORT
  , 0x00, 0x00,
  0xFF  // regA: line IRQ counter
#endif
};

/* the VDP registers #0 and #1 'shadow' RAM */
unsigned char VDPReg[2]={0x02, 0xa0};

volatile bool VDPBlank;   // used by INTerrupt (SG-1000) or by NMI (ColecoVision)

volatile unsigned int KeysStatus, PreviousKeysStatus;

#ifdef TARGET_CV
volatile unsigned char PadsStatus;
#else
volatile bool PauseRequested;   // used by NMI (SG-1000)
#endif

/* ColecoVision VDP/NMI semaphore variables */
#ifdef TARGET_CV
_Bool CV_VDP_op_pending;
_Bool CV_NMI_srv_pending;
#endif

#pragma save
#pragma disable_warning 85
void SG_VDPwrite (unsigned char lo, unsigned char hi)  __naked __preserves_regs(b,c,d,e,h,l,iyh,iyl) {
  // lo in A
  // hi in L

  VDP_SEMAPHORE_ON;

__asm
  out (#_VDPControlPort),a
  ld a,l
  out (#_VDPControlPort),a
__endasm;

  VDP_SEMAPHORE_OFF;

__asm
  ret
__endasm;
}
#pragma restore

#define HI(x)       ((x)>>8)
#define LO(x)       ((x)&0xFF)

void SG_VDPturnOnFeature (unsigned int feature) {
  /* turns on a VDP feature */
  unsigned char r=HI(feature);
  unsigned char v=LO(feature)|VDPReg[r];
  VDPReg[r]=v;
  SG_VDPwrite(v,r|0x80);
}

void SG_VDPturnOffFeature (unsigned int feature) {
  /* turns off a VDP feature */
  unsigned char r=HI(feature);
  unsigned char v=~(LO(feature))&VDPReg[r];
  VDPReg[r]=v;
  SG_VDPwrite(v,r|0x80);
}

void SG_init (void) {
  unsigned char r;
  for (r=0;r<sizeof(VDPReg_init);r++)
    SG_VDPwrite(VDPReg_init[r],r|0x80);
#ifdef TARGET_CV
  unsigned char VDPStatus=VDPStatusPort;          /* ensure there are no interrupts waiting aknowledgement in the VDP */
#endif
  SG_VDPwrite(LO(SATADDRESS),HI(SATADDRESS)|0x40);
  VDPDataPort=0xD0;                               /* ensure the sprites table is empty */
}

void SG_waitForVBlank (void) {
  VDPBlank=false;
  while (!VDPBlank);
}

#ifndef NO_FRAME_INT_HOOK
/* If non-NULL, will be called by SG_isr after acknowledging */
/* the interrupt and reading controller status */
void (*SG_theFrameInterruptHandler)(void);

void SG_setFrameInterruptHandler (void (*theHandlerFunction)(void)) __z88dk_fastcall {
  SG_theFrameInterruptHandler=theHandlerFunction;
}
#endif

#ifdef AUTODETECT_SPRITE_OVERFLOW
  bool VDPSpriteOverflow;
  bool VDPSpriteCollision;
#endif

/* Interrupt Service Routines */
#ifndef TARGET_CV
void SG_isr (void) __critical __interrupt(0) {
  unsigned char VDPStatus=VDPStatusPort;  /* this aknowledges the VDP interrupt */
#ifdef AUTODETECT_SPRITE_OVERFLOW
  VDPSpriteOverflow=(VDPStatus & 0x40);
  VDPSpriteCollision=(VDPStatus & 0x20);
#endif
#ifdef SMSVDP_SUPPORT
  if (VDPStatus & 0x80) {
#endif
    VDPBlank=true;         /* frame interrupt */
    /* read pad input */
    PreviousKeysStatus=KeysStatus;
    KeysStatus=~(((IOPortH)<<8)|IOPortL);
#ifndef NO_FRAME_INT_HOOK
    if (SG_theFrameInterruptHandler) {
      SG_theFrameInterruptHandler();
    }
#endif
#ifdef SMSVDP_SUPPORT
  }
#endif
}

void SG_nmi_isr (void) __naked {   /* this is for SG-1000/SC-3000 NMI */
    __asm
    push hl
    ld hl,#_PauseRequested
    ld (hl),#0x01
    pop hl
    retn
  __endasm;
}
#else
void SG_isr_process (void) __naked {
  __asm
    push bc       ; AF and HL already saved
    push de
    push iy
  __endasm;
  unsigned char VDPStatus=VDPStatusPort;  /* this aknowledges the VDP interrupt */
#ifdef AUTODETECT_SPRITE_OVERFLOW
  VDPSpriteOverflow=(VDPStatus & 0x40);
  VDPSpriteCollision=(VDPStatus & 0x20);
#endif
  VDPBlank=true;         /* frame interrupt */
  /* read joy input */
  PreviousKeysStatus=KeysStatus;
  IOPortCTRLmode0=0xff;  // set the controllers in mode 0 (read joys directions)
  __asm
    ex (sp),hl    ; delay before reading the joy IO ports
    ex (sp),hl
  __endasm;
  unsigned int tempKeysStatus=~(((IOPortH|0x80)<<8)|(IOPortL|0x80));
  IOPortCTRLmode1=0xff;  // set the controllers in mode 1 (read numpad keys and right trigger)
  __asm
    ex (sp),hl    ; delay before reading the joy IO ports
    ex (sp),hl
  __endasm;
  PadsStatus=((IOPortH&0x0F)<<4)|(IOPortL&0x0F);
  KeysStatus=(((IOPortH&0x40)?0:0x8000)|((IOPortL&0x40)?0:0x80))|tempKeysStatus;
#ifndef NO_FRAME_INT_HOOK
  if (SG_theFrameInterruptHandler) {
    SG_theFrameInterruptHandler();
  }
#endif
  CV_NMI_srv_pending=false;
  __asm
    pop iy
    pop de
    pop bc
    ret           ; because I am naked
  __endasm;
}

void SG_nmi_isr (void) __naked {   /* this is for ColecoVision NMI */
  __asm
  push af
  push hl
    ld hl,#_CV_VDP_op_pending
    bit 0,(hl)
    jr z,1$                        ; VDP semaphore is off, we can serve NMI now
    ld hl,#_CV_NMI_srv_pending
    ld (hl),#1                     ; semaphore is on, defer NMI
    jr 2$
1$:
    call _SG_isr_process
2$:
  pop hl
  pop af
  retn
  __endasm;
}
#endif
