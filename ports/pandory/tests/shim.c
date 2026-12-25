/* Test shim (LD_PRELOAD, never shipped): scripted cabinet keys, screenshots (PC), and with -DNULL_GL a fake GL for the ARM
   binary under qemu, where SDL's dummy driver has no OpenGL.
   KEYS="frame:scancode:d;frame:scancode:u;..."  SHOTS="frame,frame"  SHOTDIR=folder  LAST=frame (exit after it)  */
#define _GNU_SOURCE
#include <SDL2/SDL.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static int frame;
int shim_frame(void) { return frame; }
static Uint8 keys[SDL_NUM_SCANCODES];
#define REAL(t, n) static t; if (!real) real = dlsym(RTLD_NEXT, n)
void SDL_PumpEvents(void) {
    REAL(void (*real)(void), "SDL_PumpEvents");
    real();
    frame++;
    static struct { int f, sc; char d; } *ev; /* the script, read once: reading it on every call made long runs slow */
    static int n = -1;
    if (n < 0) {
        const char* s = getenv("KEYS");
        n = 0;
        ev = malloc((s ? strlen(s) / 4 + 2 : 1) * sizeof *ev);
        while (s && *s) {
            if (sscanf(s, "%d:%d:%c", &ev[n].f, &ev[n].sc, &ev[n].d) == 3) n++;
            s = strchr(s, ';'); if (s) s++;
        }
    }
    for (int i = 0; i < n; i++) {
        if (ev[i].f != frame) continue;
        SDL_Event e; memset(&e, 0, sizeof e);
        int down = ev[i].d == 'd', sc = ev[i].sc;
        e.type = down ? SDL_KEYDOWN : SDL_KEYUP;
        e.key.state = down; e.key.keysym.scancode = sc; e.key.keysym.sym = SDL_GetKeyFromScancode(sc);
        keys[sc] = down;
        SDL_PushEvent(&e);
    }
    if (getenv("LAST") && frame > atoi(getenv("LAST"))) { fprintf(stderr, "shim: last frame\n"); fflush(NULL); _exit(0); }
}
const Uint8* SDL_GetKeyboardState(int* n) { if (n) *n = SDL_NUM_SCANCODES; return keys; }
#ifdef NULL_GL
SDL_Window* SDL_CreateWindow(const char* t, int x, int y, int w, int h, Uint32 f) {
    REAL(SDL_Window* (*real)(const char*, int, int, int, int, Uint32), "SDL_CreateWindow");
    return real(t, x, y, w, h, f & ~SDL_WINDOW_OPENGL);
}
SDL_GLContext SDL_GL_CreateContext(SDL_Window* w) { return (SDL_GLContext)1; }
int SDL_GL_MakeCurrent(SDL_Window* w, SDL_GLContext c) { return 0; }
int SDL_GL_SetSwapInterval(int i) { return 0; }
void SDL_GL_GetDrawableSize(SDL_Window* w, int* a, int* b) { *a = 640; *b = 480; }
void SDL_GL_SwapWindow(SDL_Window* w) {}
const unsigned char* glGetString(unsigned e) { return (const unsigned char*)"OpenGL ES 2.0 fake"; }
void glGetShaderiv(unsigned s, unsigned p, int* v) { *v = p == 0x8B84 ? 0 : 1; }
void glGetProgramiv(unsigned s, unsigned p, int* v) { *v = p == 0x8B84 ? 0 : 1; }
void glGetIntegerv(unsigned p, int* v) { *v = p == 0x0D33 ? 4096 : 0; } /* GL_MAX_TEXTURE_SIZE as on the Mali-400 */
unsigned glCheckFramebufferStatus(unsigned t) { return 0x8CD5; }
static unsigned ids = 1;
unsigned glCreateShader(unsigned t) { return ids++; }
unsigned glCreateProgram(void) { return ids++; }
void glGenTextures(int n, unsigned* p) { while (n--) *p++ = ids++; }
void glGenBuffers(int n, unsigned* p) { while (n--) *p++ = ids++; }
void glGenFramebuffers(int n, unsigned* p) { while (n--) *p++ = ids++; }
void glGenRenderbuffers(int n, unsigned* p) { while (n--) *p++ = ids++; }
#else
extern void glReadPixels(int, int, int, int, unsigned, unsigned, void*);
void SDL_GL_SwapWindow(SDL_Window* w) {
    REAL(void (*real)(SDL_Window*), "SDL_GL_SwapWindow");
    const char* s = getenv("SHOTS");
    while (s && *s) {
        static int last;
        if (atoi(s) <= frame && atoi(s) > last) { /* the first picture at or after it */
            last = atoi(s);
            int a, b; SDL_GL_GetDrawableSize(w, &a, &b);
            unsigned char* p = malloc(a * b * 4); char name[512];
            glReadPixels(0, 0, a, b, 0x1908, 0x1401, p);
            snprintf(name, sizeof name, "%s/%06d.ppm", getenv("SHOTDIR") ? getenv("SHOTDIR") : ".", last);
            FILE* f = fopen(name, "wb"); fprintf(f, "P6 %d %d 255\n", a, b);
            for (int y = b - 1; y >= 0; y--) for (int x = 0; x < a; x++) fwrite(p + (y * a + x) * 4, 1, 3, f);
            fclose(f); free(p);
        }
        s = strchr(s, ','); if (s) s++;
    }
    real(w);
}
#endif
