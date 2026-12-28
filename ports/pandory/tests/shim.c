/* Test shim (LD_PRELOAD, never shipped): scripted cabinet keys, screenshots (PC), and with -DNULL_GL a fake GL for the ARM
   binary under qemu, where SDL's dummy driver has no OpenGL.
   KEYS="frame:scancode:d;frame:scancode:u;..."  SHOTS="frame,frame"  SHOTDIR=folder  LAST=frame (exit after it)
   PICHASH=1 (PC): a hash of every picture shown, and a clock that follows the frames, to compare two builds.
   PICSAVE=n (PC): picture n as pic-n.ppm in SHOTDIR; PICEVERY=n: every nth picture.
   PICOUT=fifo / PICIN=fifo (PC): two builds side by side, the second one compares every picture with the first one's.  */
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
/* with GLHASH or PICHASH the clock follows the frames: some effects move by real time, which would make every run differ */
#include <time.h>
#include <sys/syscall.h>
int clock_gettime(clockid_t c, struct timespec* t) {
    static int fake = -1; if (fake < 0) fake = getenv("GLHASH") != NULL || getenv("PICHASH") != NULL;
    if (!fake || c != CLOCK_MONOTONIC) return syscall(SYS_clock_gettime, c, t);
    long long ns = 1000000000ll + frame * 11111111ll; t->tv_sec = ns / 1000000000; t->tv_nsec = ns % 1000000000; return 0;
}
#ifdef NULL_GL
SDL_Window* SDL_CreateWindow(const char* t, int x, int y, int w, int h, Uint32 f) {
    REAL(SDL_Window* (*real)(const char*, int, int, int, int, Uint32), "SDL_CreateWindow");
    return real(t, x, y, w, h, f & ~SDL_WINDOW_OPENGL);
}
SDL_GLContext SDL_GL_CreateContext(SDL_Window* w) { return (SDL_GLContext)1; }
int SDL_GL_MakeCurrent(SDL_Window* w, SDL_GLContext c) { return 0; }
int SDL_GL_SetSwapInterval(int i) { return 0; }
void SDL_GL_GetDrawableSize(SDL_Window* w, int* a, int* b) { *a = 640; *b = 480; }
/* GLHASH=n: every n pictures print a hash of the vertices and one of the textures given to GL for that picture, to compare two builds */
static unsigned long long gl_h = 14695981039346656037ull; static int pictures;
static void gl_hash(const void* p, size_t n) {
    static int on = -1; if (on < 0) on = getenv("GLHASH") != NULL;
    const unsigned* w = p; if (on && p) for (n /= 4; n; n--) gl_h = (gl_h ^ *w++) * 1099511628211ull;
}
static double gl_sum; static long gl_n, gl_bad; /* another build rounds differently: the sum is compared with a tolerance */
static int gl_dump(void) { static int d = -1; if (d < 0) d = getenv("GLDUMP") ? atoi(getenv("GLDUMP")) : 0; return d && pictures + 1 == d; }
void glBufferData(unsigned t, long n, const void* p, unsigned u) {
    gl_hash(p, n);
    if (getenv("GLHASH") && p) for (long i = 0; i < n / 4; i++) { float v = ((const float*)p)[i]; if (v - v == 0) gl_sum += v < 0 ? -v : v; else gl_bad++; gl_n++; }
    if (gl_dump()) for (long i = 0; i < n / 4; i++) fprintf(stderr, "V %ld %ld %08x %.9g\n", n, i, ((const unsigned*)p)[i], ((const float*)p)[i]); /* one picture's vertices */
}
static unsigned long long tex_h; /* textures separately */
void glTexImage2D(unsigned t, int l, int i, int w, int h, int b, unsigned f, unsigned y, const void* p) {
    unsigned long long keep = gl_h; gl_h = 14695981039346656037ull;
    gl_hash(p, (size_t)w * h * (y != 0x1401 ? 2 : f == 0x1908 ? 4 : f == 0x1907 ? 3 : f == 0x190A ? 2 : 1));
    if (getenv("GLTEX")) fprintf(stderr, "T %d %dx%d %x %x %016llx\n", pictures + 1, w, h, f, y, gl_h);
    tex_h = tex_h * 31 + gl_h; gl_h = keep;
}
void SDL_GL_SwapWindow(SDL_Window* w) {
    static int every = -1; if (every < 0) every = getenv("GLHASH") ? atoi(getenv("GLHASH")) : 0;
    if (every && ++pictures % every == 0) fprintf(stderr, "GLHASH %d %016llx %016llx %ld %.6e %ld\n", pictures, gl_h, tex_h, gl_n, gl_sum, gl_bad); gl_n = gl_bad = 0; gl_sum = 0;
    gl_h = 14695981039346656037ull; tex_h = 0;
}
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
    static int picture, hash = -1, save, every;
    if (hash < 0) hash = getenv("PICHASH") != NULL, save = getenv("PICSAVE") ? atoi(getenv("PICSAVE")) : 0, every = getenv("PICEVERY") ? atoi(getenv("PICEVERY")) : 0;
    picture++;
    if (hash) {
        int a, b; SDL_GL_GetDrawableSize(w, &a, &b);
        static unsigned* p; if (!p) p = malloc(a * b * 4);
        glReadPixels(0, 0, a, b, 0x1908, 0x1401, p);
        unsigned long long h = 14695981039346656037ull;
        for (int i = 0; i < a * b; i++) h = (h ^ (p[i] & 0xFFFFFF)) * 1099511628211ull; /* alpha is not shown */
        fprintf(stderr, "PIC %d %016llx\n", picture, h);
        static FILE *out, *in; static unsigned* q;
        if (picture == 1 && getenv("PICOUT")) out = fopen(getenv("PICOUT"), "wb");
        if (picture == 1 && getenv("PICIN")) in = fopen(getenv("PICIN"), "rb"), q = malloc(a * b * 4);
        if (out) fwrite(p, 4, a * b, out);
        if (in && fread(q, 4, a * b, in) == (size_t)(a * b)) {
            int most = 0, many = 0; /* the largest difference, and the pixels off by more than 3 of 255 */
            const unsigned char *x = (void*)p, *y = (void*)q;
            for (int i = 0; i < a * b * 4; i++) if (i % 4 != 3) { int d = x[i] > y[i] ? x[i] - y[i] : y[i] - x[i]; if (d > most) most = d; many += d > 3; }
            fprintf(stderr, "CMP %d %d %d\n", picture, most, many);
        }
        if (picture == save || (every && picture % every == 0)) {
            char name[512]; snprintf(name, sizeof name, "%s/pic-%d.ppm", getenv("SHOTDIR") ? getenv("SHOTDIR") : ".", picture);
            FILE* f = fopen(name, "wb"); fprintf(f, "P6 %d %d 255\n", a, b);
            for (int y = b - 1; y >= 0; y--) for (int x = 0; x < a; x++) fwrite(p + y * a + x, 1, 3, f);
            fclose(f);
        }
    }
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
