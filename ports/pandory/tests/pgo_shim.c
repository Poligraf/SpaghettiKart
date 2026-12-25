/* Instrumented (PGO gen) build only. libgcov of the Ubuntu 24.04 GCC 13 calls glibc 2.39's __fcntl_time64 to lock .gcda files;
   the device has glibc 2.26, where the call is plain fcntl (libgcov is built with 64-bit file offsets: the F_SETLK* values it passes
   are already the 64 variants). Not part of the shipped game. */
#include <stdarg.h>
extern int fcntl(int, int, ...);
int __fcntl_time64(int fd, int cmd, ...)
{
	va_list ap; va_start(ap, cmd);
	void* arg = va_arg(ap, void*);
	va_end(ap);
	return fcntl(fd, cmd, arg);
}

/* The game ends with _Exit, which skips libgcov's own exit hook: write the counts here. */
#include <unistd.h>
extern void __gcov_dump(void);
void _Exit(int code)
{
	__gcov_dump();
	_exit(code);
}
