/* fxcheck_io.h - C interface to the libc calls used by gta3fxcheck. */
#ifndef FXCHECK_IO_H
#define FXCHECK_IO_H
#ifdef __cplusplus
extern "C" {
#endif
int  fxio_open(void);              /* 1 if E:\ or C:\gta3fx.txt was opened */
void fxio_write(const char *text);
void fxio_close(void);
long fxio_ms(void);                /* milliseconds from clock() (coarse on device) */
long long fxio_us(void);           /* wall clock, microseconds (gettimeofday) */
#ifdef __cplusplus
}
#endif
#endif
