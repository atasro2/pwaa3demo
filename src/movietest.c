#include "global.h"
#include "debug.h"
#include "animation.h"
#include "background.h"
#include "main.h"
#include "graphics.h"
#include "ewram.h"
#include "save.h"
#include "sound.h"
#include "constants/process.h"
#include "constants/oam_allocations.h"

extern char gUnknown_080281F0[];
extern char gUnknown_08028208[];
extern char gUnknown_08028214[];
extern char gUnknown_08028220[];
extern char gUnknown_0802822C[];
extern char gUnknown_08028238[];

void DebugMovieInit(struct DebugContext * debugCtx) {
    struct IORegisters * ioRegs = &gIORegisters;
    struct CourtScrollDebug * courtScrollDebug = &debugCtx->menu.courtScroll;
    struct AnimationListEntry * anim;
    anim = FindAnimationFromAnimId(0xFF);
    courtScrollDebug->animPtr = anim;
    courtScrollDebug->anim = *anim;
    ClearAllAnimationSprites();
    anim->flags = 0;
    courtScrollDebug->selectedOption = 0;
    courtScrollDebug->stateFlag = 0;
    debugCtx->currentSubMenuProcess++;
    ioRegs->lcd_dispcnt &= ~DISPCNT_BG1_ON;
    CopyBGDataToVram(2);
    PlayPersonAnimation(17 , 0, 0, 0);
}

void DebugMovieMain(struct DebugContext * debugCtx) {
    struct CourtScroll * courtScroll = &gCourtScroll;
    struct CourtScrollDebug * courtScrollDebug = &debugCtx->menu.courtScroll;
    u32 r8 = 0;
    FindAnimationFromAnimId(0xFF); // !??
    if(courtScroll->state)
        return;
    DebugPrintString("                       ", 0, 2);
    if(gJoypad.pressedKeys & DPAD_UP) {
        courtScrollDebug->selectedOption--;
        r8 = 1;
        if(courtScrollDebug->selectedOption < 0) {
            courtScrollDebug->selectedOption = 2;
        }
    } else if(gJoypad.pressedKeys & DPAD_DOWN) {
        courtScrollDebug->selectedOption++;
        r8 = 1;
        if(courtScrollDebug->selectedOption > 2) {
            courtScrollDebug->selectedOption = 0;
        }
    } else if(gJoypad.pressedKeys & A_BUTTON) {
        void * pal = NULL;
        switch(courtScrollDebug->selectedOption) {
            case 0:
                pal = gPalCourtScroll;
                if(courtScrollDebug->stateFlag) {
                    SetCourtScrollPersonAnim(1, 1, 0x11, 0);
                } else {
                    SetCourtScrollPersonAnim(1, 0x1000, 3, 0);
                }
                break;
            case 1:
                pal = gPalCourtScroll;
                if(courtScrollDebug->stateFlag) {
                    SetCourtScrollPersonAnim(2, 1, 0x11, 0);
                }
                break;
            case 2:
                pal = gPalCourtScroll;
                if(courtScrollDebug->stateFlag) {
                    SetCourtScrollPersonAnim(0, 1, 3, 0);
                }
                break;
            default:
                break;
        }
        if(courtScrollDebug->stateFlag) {
            InitCourtScroll(pal, 30, 31, 1);
            courtScrollDebug->stateFlag = 0;
        } else {
            InitCourtScroll(pal, 0, 31, 0x1000);
            courtScrollDebug->stateFlag = 1;
        }
    }
    if(r8) {
        courtScrollDebug->stateFlag = 0;
        switch(courtScrollDebug->selectedOption) {
            case 0:
                CopyBGDataToVram(2);
                PlayPersonAnimation(17,0,0,0);
                break;
            case 1:
                CopyBGDataToVram(2);
                PlayPersonAnimation(17,0,0,0);
                break;
            case 2:
                CopyBGDataToVram(1);
                PlayPersonAnimation(3,0,0,0);
                break;
            default:
                break;
        }
    }
    DebugPrintString("MOVIE TEST", 10, 5);
    DebugPrintString(" MOVIE00", 10, 6);
    DebugPrintString(" MOVIE01", 10, 7);
    DebugPrintString(" MOVIE02", 10, 8);
    DebugPrintString(">", 10, 6 + courtScrollDebug->selectedOption);
}

void DebugMovieStartPlayback(struct DebugContext * debugCtx) {
    struct CourtScrollDebug * courtScrollDebug = &debugCtx->menu.courtScroll;
    DestroyAnimation(&gAnimation[0xFF]); // !!!!?????
    *courtScrollDebug->animPtr = courtScrollDebug->anim;
    gMain.process[GAME_PROCESS_STATE] = 3;
}

void (*gDebugMovieTestStates[])(struct DebugContext *ctx) = {
    DebugMovieInit,
    DebugMovieMain,
    DebugMovieStartPlayback,
};

void DebugSubMenuMovieMain(struct DebugContext * debugCtx) {
    if(gJoypad.pressedKeys & START_BUTTON)
        debugCtx->currentSubMenuProcess = 2;
    DebugPrintClearRect(10, 20, 5, 10);
    gDebugMovieTestStates[debugCtx->currentSubMenuProcess](debugCtx);
}