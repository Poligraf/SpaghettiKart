// Test builds only: SPAGHETTIKART_TRACK=0..15 starts every Grand Prix on that track (cup * 4 + place in the cup), =cycle: the next one each time.
#include <libultraship.h>
#include <cstdio>
#include <cstdlib>
#include "engine/World.h"
#include "engine/Cup.h"
extern "C" void pandory_test_track(void) {
    const char* s = getenv("SPAGHETTIKART_TRACK");
    if (s == nullptr) {
        return;
    }
    static int next = 0;
    int n = *s == 'c' ? next++ % 16 : atoi(s); // "cycle": another track every race
    GetWorld()->SetCupIndex(n / 4);
    GetWorld()->SetCurrentCup(GetWorld()->Cups[n / 4]);
    GetWorld()->GetCurrentCup()->CursorPosition = n % 4;
    fprintf(stderr, "test: track %d, %s\n", n, GetWorld()->GetCurrentCup()->GetTrack().c_str());
}
