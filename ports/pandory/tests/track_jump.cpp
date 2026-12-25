// Test builds only: SPAGHETTIKART_TRACK=0..15 starts every Grand Prix on that track (cup * 4 + place in the cup).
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
    int n = atoi(s);
    GetWorld()->SetCupIndex(n / 4);
    GetWorld()->SetCurrentCup(GetWorld()->Cups[n / 4]);
    GetWorld()->GetCurrentCup()->CursorPosition = n % 4;
    fprintf(stderr, "test: track %d, %s\n", n, GetWorld()->GetCurrentCup()->GetTrack().c_str());
}
