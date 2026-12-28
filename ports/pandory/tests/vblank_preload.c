/* Test aid (LD_PRELOAD, PC build): a display that refreshes at 59.52 Hz (the cabinet's panel) behind /dev/dri/card0, for vblank.c.
   VBL_FAIL=n: the n-th wait fails. SWAP_MS=n: every swap takes that long (the GPU's work). After neogeo-launcher's test of the same name. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#undef open
#include <math.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
static int mine = -1;
int open(const char* path, int flags, ...) {
    static int (*real)(const char*, int, ...);
    va_list a; va_start(a, flags); int mode = va_arg(a, int); va_end(a);
    if (!real) real = (int (*)(const char*, int, ...))dlsym(RTLD_NEXT, "open");
    if (!strcmp(path, "/dev/dri/card0")) return mine = real("/dev/null", flags);
    return real(path, flags, mode);
}
int open64(const char* path, int flags, ...) {
    va_list a; va_start(a, flags); int mode = va_arg(a, int); va_end(a);
    return open(path, flags | O_LARGEFILE, mode);
}
int ioctl(int fd, unsigned long req, ...) {
    static int (*real)(int, unsigned long, ...); static int n;
    va_list a; va_start(a, req); void* p = va_arg(a, void*); va_end(a);
    if (!real) real = (int (*)(int, unsigned long, ...))dlsym(RTLD_NEXT, "ioctl");
    if (fd != mine || (req & 0xFF) != 0x3a) return real(fd, req, p);
    if (getenv("VBL_FAIL") && ++n >= atoi(getenv("VBL_FAIL"))) { errno = EINVAL; return -1; }
    unsigned* v = p; struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t);
    double now = t.tv_sec * 1e3 + t.tv_nsec / 1e6, V = 1000 / 59.52, c = floor(now / V), k = v[0] ? c + v[1] : v[1]; /* relative, absolute */
    if (k < c) k = c;
    double at = k * V;
    if (at > now) { t.tv_sec = 0; t.tv_nsec = (long)((at - now) * 1e6); nanosleep(&t, NULL); }
    v[1] = (unsigned)k; ((long*)(v + 2))[0] = (long)(at / 1000); ((long*)(v + 2))[1] = (long)(fmod(at, 1000) * 1000);
    return 0;
}
void SDL_GL_SwapWindow(void* w) {
    static void (*real)(void*); if (!real) real = (void (*)(void*))dlsym(RTLD_NEXT, "SDL_GL_SwapWindow");
    if (getenv("SWAP_MS")) usleep(atoi(getenv("SWAP_MS")) * 1000);
    real(w);
}
