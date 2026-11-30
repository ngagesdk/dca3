/* fxcheck_io.c - libc access for gta3fxcheck, compiled as C.
 * The SDK's libc headers typedef wchar_t, which is a keyword in C++, so
 * C++ translation units must not include them. All stdio/clock use for the
 * self test lives here behind a plain C interface (fxcheck_io.h). */
#include <stdio.h>
#include <time.h>
#include <sys/time.h>
#ifdef __SYMBIAN32__
#include <sys/reent.h>   /* CloseSTDLIB */
#else
#define CloseSTDLIB() ((void)0)   /* host test build */
#endif
#include "fxcheck_io.h"

static FILE *g_out;

int fxio_open(void)
{
	g_out = fopen("E:\\gta3fx.txt", "w");      /* memory card */
	if(!g_out) g_out = fopen("C:\\gta3fx.txt", "w");
	if(g_out) { fputs("started\n", g_out); fflush(g_out); }
	return g_out != 0;
}

void fxio_write(const char *text)
{
	if(g_out) { fputs(text, g_out); fflush(g_out); }   /* survive a crash mid-run */
}

void fxio_close(void)
{
	if(g_out) fclose(g_out);
	g_out = 0;
	CloseSTDLIB();   /* ESTLIB keeps per-thread state; release it before exit */
}

long fxio_ms(void)
{
	return (long)(clock() * 1000L / CLOCKS_PER_SEC);
}

/* Wall clock in microseconds. clock() is not usable for timing on the
 * N-Gage (it read 0 ms for 100k iterations in the first hardware run). */
long long fxio_us(void)
{
	struct timeval tv;
	gettimeofday(&tv, 0);
	return (long long)tv.tv_sec * 1000000LL + tv.tv_usec;
}
