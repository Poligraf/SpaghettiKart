// Pandory DX: frame pace, frame skip, profile line, cabinet keys.
#include <SDL2/SDL.h>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <csignal>
#include <time.h>
#include <unistd.h>
#include <libultraship/bridge.h>
#include "ship/Context.h"
#include "ship/config/Config.h"
#include "pandory_port.h"
#include "vblank.h"

extern "C" {
extern void (*gPandoryBeforeSwap)(void), (*gPandoryAfterSwap)(void); // libultraship, gfx_sdl2.cpp
extern int gPandorySkipPicture;    // libultraship, Fast3dWindow.cpp
extern size_t PandoryTrimSprites(size_t maxBytes); // libultraship, interpreter.cpp
extern int gPandoryDraws, gPandoryTris; // libultraship, gfx_opengl.cpp
extern int gPandoryTimeGl;
extern volatile sig_atomic_t gPandoryStop;
extern const unsigned long long (*gPandoryShaders)[2];
extern int gPandoryShaderCount, gPandoryWarm, gPandoryPrograms, gPandoryLogPrograms, gPandoryLoads;
extern double gPandoryProgramMs, gPandoryLoadMs;
extern long long gPandoryGlNs, gPandoryTexNs;
extern double gPandoryRunMs, gPandoryGuiMs, gPandorySwapMs;
extern int32_t gGamestate;
extern uint16_t gIsGamePaused;
extern uintptr_t gNextFreeMemoryAddress;
extern uintptr_t gPandoryPoolStart;
int gPandoryScreens;               // src/main.c: read the picture back for the trackside screens
}

// The shader programs of the menus and of all tracks, from "program:" lines of the log (tests/shader_list.py).
static const unsigned long long sShaders[][2] = {
#include "pandory_shaders.inc"
};

static double now_ms() {
    timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000.0 + t.tv_nsec / 1e6;
}
static int env_int(const char* name, int def) {
    const char* s = getenv(name);
    return s && *s ? atoi(s) : def;
}

static const double FRAME_MS = 1000.0 / 30.0; // the game: 30 pictures a second, 2 logic steps each
static size_t sSpriteMax, sSpriteBytes;
static int sSkipMost, sProfile, sPace;
static double sDeadline, sBegin, sMark;
static int sSkipsInRow;
static double sLogic, sLists, sDraw, sGui, sSwap, sAudioWait, sWait, sBusyWorst;
static std::atomic<double> sAudioCpu{ 0 };
static int sFrames, sSkipped, sTimed; // sTimed: pictures whose time inside the GL driver was measured (1 in 8)
static double sWindowStart;
static int sWindowState = -1;

// The pace by the display's refresh: a picture is handed over every second refresh. A timer of 33.3 ms beside a display of
// 59.5 Hz leaves a picture on the screen for one refresh or three every two seconds, and more often when the work varies.
static bool sVblank, sSwapped;
static double sWaitBefore; // sWait when the frame began
static double sWaitInSwap; // waited since the last mark
static unsigned sTarget, sShown; // the refresh to hand the next picture over at; the count when the last one was shown
static int sLateRefreshes, sUneven;
static void before_swap(void);
static void after_swap(void);

static void window_reset(double t) {
    sUneven = 0;
    sLogic = sLists = sDraw = sGui = sSwap = sAudioWait = sWait = sBusyWorst = 0;
    sAudioCpu = 0;
    sFrames = sSkipped = sTimed = 0;
    gPandoryGlNs = gPandoryTexNs = 0;
    gPandoryDraws = gPandoryTris = 0;
    gPandoryPrograms = gPandoryLoads = 0;
    gPandoryProgramMs = gPandoryLoadMs = 0;
    sWindowStart = t;
}

static void init_once() {
    static bool done;
    if (done) {
        return;
    }
    done = true;
    sSkipMost = env_int("SPAGHETTIKART_FRAMESKIP", 1);
    if (sSkipMost < 0) sSkipMost = 0;
    if (sSkipMost > 4) sSkipMost = 4;
    sProfile = env_int("SPAGHETTIKART_PROFILE", 0);
    sPace = env_int("SPAGHETTIKART_PACE", 1);
    gPandoryLogPrograms = sProfile;
    if (env_int("SPAGHETTIKART_WARM", 1)) {
        gPandoryShaders = sShaders;
        gPandoryShaderCount = (int)(sizeof(sShaders) / sizeof(sShaders[0]));
    }
    fprintf(stderr, "shader programs made ahead in the menus: %d\n", gPandoryShaderCount);
    sSpriteMax = (size_t)env_int("SPAGHETTIKART_SPRITES_MB", 12) << 20;
    fprintf(stderr, "kart sprites: at most %d MB kept\n", (int)(sSpriteMax >> 20));
    double period = 0;
    if (sPace && env_int("SPAGHETTIKART_VBLANK", 1) && vb_open(&period)) {
        sVblank = true;
        fprintf(stderr, "pace: the display's refresh, %.2f Hz, a picture every second one\n", 1000 / period);
        gPandoryBeforeSwap = before_swap;
        gPandoryAfterSwap = after_swap;
    } else {
        fprintf(stderr, "pace: %s\n", sPace ? "a timer, 30 pictures a second" : "none");
    }
    gPandoryScreens = env_int("SPAGHETTIKART_SCREENS", 0);
    fprintf(stderr, "trackside screens: %s\n", gPandoryScreens ? "live" : "off");
    fprintf(stderr, "frame skip: %s (%d in a row at most)\n", sSkipMost ? "on" : "off", sSkipMost);
    fprintf(stderr, "profile: %s\n", sProfile ? "on" : "off (set SPAGHETTIKART_PROFILE=1 in the launcher)");
}

void pandory_audio_ms(double ms) {
    sAudioCpu = sAudioCpu + ms; // one writer (the sound thread) while the window runs
}

// 0 THREAD5_START, 1 LEVEL_SCRIPT_EXECUTE (race logic done), 2 BEFORE_DISPLAY_LISTS, 3 AFTER_DISPLAY_LISTS
void pandory_mark(int event) {
    double t = now_ms();
    // The picture is drawn while the lists are being finished: count that time once, as drawing.
    double drawn = gPandoryRunMs + gPandoryGuiMs + gPandorySwapMs + sWaitInSwap;
    sWaitInSwap = 0;
    if (event == 1) {
        sLogic += t - sMark - drawn;
    } else if (event == 2) {
        sLists += t - sMark - drawn;
    }
    sDraw += gPandoryRunMs;
    sGui += gPandoryGuiMs;
    sSwap += gPandorySwapMs;
    gPandoryRunMs = gPandoryGuiMs = gPandorySwapMs = 0;
    sMark = t;
}

static void before_swap(void) {
    sSwapped = true;
    if (!sVblank) {
        return;
    }
    const double t = now_ms();
    const unsigned count = vb_count();
    if (count == 0xFFFFFFFFu) { // the timer paces from here on
        sVblank = false;
        return;
    }
    int late = (int)(count - sTarget);
    if (sTarget == 0 || late > 6 || late < -6) { // the first picture, or after loading: do not run after it
        sTarget = count;
        late = 0;
    }
    if (late < 0) {
        vb_wait_until(sTarget);
        late = 0;
        const double waited = now_ms() - t;
        sWait += waited;
        gPandorySwapMs -= waited; // it is not the swap's time
        sWaitInSwap += waited;
    }
    sLateRefreshes = late;
    sTarget += 2;
}

static void after_swap(void) {
    const unsigned count = sVblank ? vb_count() : 0;
    if (count != 0 && sShown != 0 && count - sShown != 2) {
        sUneven++;
    }
    sShown = count;
}

void pandory_frame_begin(void) {
    init_once();
    gPandoryWarm = gGamestate != 4; // not in a race
    sSwapped = false;
    sWaitBefore = sWait;
    sBegin = sMark = now_ms();
    if (sDeadline == 0) {
        sDeadline = sBegin + FRAME_MS;
        window_reset(sBegin);
    }
}

static int rss_kb() {
    long size = 0, rss = 0;
    if (FILE* f = fopen("/proc/self/statm", "r")) {
        if (fscanf(f, "%ld %ld", &size, &rss) != 2) rss = 0;
        fclose(f);
    }
    return (int)(rss * (sysconf(_SC_PAGESIZE) / 1024));
}

#ifdef PANDORY_TEST
extern "C" void pandory_state_probe(void);
#endif
void pandory_frame_end(double audioWaitMs) {
    sSpriteBytes = PandoryTrimSprites(sSpriteMax);
#ifdef PANDORY_TEST
    pandory_state_probe();
#endif
    double t = now_ms();
    double busy = t - sBegin - (sWait - sWaitBefore);
    sAudioWait += audioWaitMs;
    if (busy > sBusyWorst) sBusyWorst = busy;
    sFrames++;
    if (gPandorySkipPicture) sSkipped++;
    else if (gPandoryTimeGl) sTimed++;

    // Pace. More than half a frame late: the next picture is not drawn, at most sSkipMost in a row.
    double late;
    if (sVblank) {
        if (!sSwapped) { // no picture this time: its refresh passes all the same
            const unsigned count = vb_count();
            sLateRefreshes = (int)(count - sTarget);
            if (sLateRefreshes < 0 && !gPandorySkipPicture) {
                vb_wait_until(sTarget);
                sWait += now_ms() - t;
            }
            sTarget += 2;
        }
        late = sLateRefreshes >= 1 && sLateRefreshes <= 6 ? FRAME_MS : 0;
    } else {
        late = t - sDeadline;
        if (late < 0 && sPace) {
            timespec ts = { 0, (long)(-late * 1e6) };
            nanosleep(&ts, nullptr);
            sWait += now_ms() - t;
        }
    }
    bool racing = gGamestate == 4 && gIsGamePaused == 0;
    if (racing && late > FRAME_MS / 2 && sSkipsInRow < sSkipMost) {
        gPandorySkipPicture = 1;
        sSkipsInRow++;
    } else {
        gPandorySkipPicture = 0;
        sSkipsInRow = 0;
    }
    static unsigned pictures;
    if (!gPandorySkipPicture) gPandoryTimeGl = sProfile && ++pictures % 8 == 0;
    if (late > 100) { // loading, or hopelessly behind: do not run after it
        sDeadline = now_ms();
    }
    sDeadline += FRAME_MS;

    // The profile line: races and other states apart, long stalls (loading) left out.
    t = now_ms();
    int state = gGamestate * 2 + (gIsGamePaused != 0);
    if (state != sWindowState || busy > 400) {
        sWindowState = state;
        window_reset(t);
        return;
    }
    if (sFrames >= 60) {
        if (sProfile) {
            int drawn = sFrames - sSkipped;
            double n = sFrames, d = drawn ? drawn : 1, sec = (t - sWindowStart) / 1000;
            fprintf(stderr,
                    "profile: %.1f steps/s (30 = full speed), %.1f pictures/s | a frame: logic %.1f lists %.1f | a drawn picture: draw %.1f (GL driver %.1f, textures %.1f) "
                    "gui %.1f present %.1f, %d draws %d triangles | sound %.1f (own thread) waited %.1f | idle %.1f worst %.0f ms | %d of %d pictures skipped, %d not after two refreshes | made %d programs (%.0f ms), %d slow lookups (%.0f ms) | "
                    "state %d | rss %d MB, sprites %.1f MB, pool %d KB\n",
                    n / sec, drawn / sec, sLogic / n, sLists / n, sDraw / d, sTimed ? gPandoryGlNs / 1e6 / sTimed : 0.0, sTimed ? gPandoryTexNs / 1e6 / sTimed : 0.0, sGui / d, sSwap / d, (int)(gPandoryDraws / d), (int)(gPandoryTris / d), sAudioCpu.load() / n, sAudioWait / n,
                    sWait / n, sBusyWorst, sSkipped, sFrames, sUneven, gPandoryPrograms, gPandoryProgramMs, gPandoryLoads, gPandoryLoadMs, (int)gGamestate, rss_kb() / 1024, sSpriteBytes / 1048576.0,
                    (int)((gNextFreeMemoryAddress - gPandoryPoolStart) / 1024));
        }
        window_reset(t);
    }
}

static void def_int(const char* name, int v) {
    if (CVarGetInteger(name, -12345) == -12345) {
        CVarSetInteger(name, v);
    }
}

void pandory_defaults(void) {
    auto conf = Ship::Context::GetRawInstance()->GetConfig();
    conf->SetBool("Window.Fullscreen.Enabled", getenv("SPAGHETTIKART_WINDOW") == nullptr);
    def_int("gSdlWindowedFullscreen", 1);     // SDL_WINDOW_FULLSCREEN_DESKTOP
    def_int("gVsyncEnabled", 0);              // the pace is kept in pandory_frame_end
    def_int("gTextureFilter", 1);             // linear: one texture read a pixel (the N64 filter takes three)
    def_int("gMSAAValue", 1);
    def_int("gDisableLod", 0);                // the N64's simpler models at a distance
    def_int("gInterpolationFPS", 30);
    def_int("gSkipIntro", 2);
    def_int("gDeveloperTools.LogLevel", 2);
}

int pandory_quit_held(void) {
    if (gPandoryStop) { // SIGTERM, SIGINT
        return 1;
    }
    const Uint8* k = SDL_GetKeyboardState(nullptr);
    return (k[SDL_SCANCODE_1] && k[SDL_SCANCODE_D]) || (k[SDL_SCANCODE_2] && k[SDL_SCANCODE_N]);
}
