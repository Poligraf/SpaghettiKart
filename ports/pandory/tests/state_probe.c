/* Test builds only (-DPANDORY_TEST=ON, never the device): prints the game's own state after every frame when
   SPAGHETTIKART_STATE=1. tests/buttons_test.py reads it. */
#include <libultraship.h>
#include <stdio.h>
#include <stdlib.h>
#include "mk64.h"
#include "main.h"
#include "common_structs.h"
#include "defines.h"
extern s16 D_80164678[];
extern s8 gHUDModes;
extern u16 gIsGamePaused;
extern int shim_frame(void) __attribute__((weak)); /* tests/shim.c: the scripts count in these */
extern s32 gPlayerCountSelection1;
extern u16 gIsInQuitToMenuTransition, gQuitToMenuTransitionCounter;
extern s32 gRaceState, gMenuSelection;
void pandory_state_probe(void) {
    static int on = -1;
    static int frame;
    static int autodrive = -1; /* SPAGHETTIKART_AUTODRIVE=1: the CPU steers the players' karts, for long realistic races */
    if (autodrive < 0) autodrive = getenv("SPAGHETTIKART_AUTODRIVE") != NULL;
    if (autodrive && gGamestate == RACING && gRaceState == 3) {
        gPlayerOne->type |= PLAYER_CPU;
        if (gPlayerCountSelection1 == 2) gPlayerTwo->type |= PLAYER_CPU;
    }
    static int most = -1, raced; /* SPAGHETTIKART_RACE_FRAMES=n: back to the track menu after n frames of racing */
    if (most < 0) most = getenv("SPAGHETTIKART_RACE_FRAMES") ? atoi(getenv("SPAGHETTIKART_RACE_FRAMES")) : 0;
    if (most && gGamestate == RACING && gRaceState == 3 && !gIsInQuitToMenuTransition && ++raced >= most) {
        raced = 0;
        gGotoMode = COURSE_SELECT_MENU_FROM_QUIT;
        gQuitToMenuTransitionCounter = 5;
        gIsInQuitToMenuTransition = 1;
    }
    if (on < 0) on = getenv("SPAGHETTIKART_STATE") != NULL;
    if (!on) return;
    fprintf(stderr, "STATE f=%d p=%d gs=%d menu=%d race=%d pause=%d btn=%04x sx=%d sy=%d speed=%.2f x=%.1f y=%.1f z=%.1f rot=%d item=%d eff=%08x zoom=%d p2btn=%04x p2sx=%d p2sy=%d p2speed=%.2f p2y=%.1f hud=%d\n",
            frame++, shim_frame ? shim_frame() : 0, (int)gGamestate, (int)gMenuSelection, (int)gRaceState, (int)gIsGamePaused, gControllerOne->button,
            gControllerOne->rawStickX, gControllerOne->rawStickY, gPlayerOne->speed, gPlayerOne->pos[0], gPlayerOne->pos[1],
            gPlayerOne->pos[2], gPlayerOne->rotation[1], (int)gPlayerOne->currentItemCopy, (unsigned)gPlayerOne->effects,
            (int)D_80164678[0], gControllerTwo->button, gControllerTwo->rawStickX, gControllerTwo->rawStickY,
            gPlayerTwo->speed, gPlayerTwo->pos[1], (int)gHUDModes);
}
