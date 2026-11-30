// fx_scan.cpp - see fx_scan.h
#include "fx_scan.h"
#include <stdarg.h>
#include <stdlib.h>

namespace fx {

static inline bool IsSpace(char c) { return c == ' ' || (unsigned char)(c - '\t') < 5; }

int ScanReals(const char *s, const char *fmt, ...)
{
	va_list ap;
	va_start(ap, fmt);
	int stored = 0;
	bool converted = false;   // a conversion was attempted with input left
	for(const char *f = fmt; *f; f++) {
		if(IsSpace(*f)) {
			while(IsSpace(*s)) s++;
			continue;
		}
		if(*f != '%' || f[1] == '%') {
			if(*f == '%') f++;
			if(*s != *f) break;
			s++;
			continue;
		}
		char conv = *++f;
		if(conv == '\0') break;
		if(conv != 'c')
			while(IsSpace(*s)) s++;
		if(*s == '\0') {
			va_end(ap);
			return converted || stored ? stored : -1;
		}
		converted = true;
		switch(conv) {
		case 's': {
			char *d = va_arg(ap, char*);
			while(*s && !IsSpace(*s)) *d++ = *s++;
			*d = '\0';
			break;
		}
		case 'c':
			*va_arg(ap, char*) = *s++;
			break;
		case 'd': case 'i': case 'u': case 'x': {
			char *e;
			long v = conv == 'x' ? (long)strtoul(s, &e, 16) : conv == 'u' ? (long)strtoul(s, &e, 10) : strtol(s, &e, 10);
			if(e == s) goto done;
			*va_arg(ap, int*) = (int)v;
			s = e;
			break;
		}
		case 'f': {
			const char *e;
			Real v = ParseReal(s, &e);
			if(e == s) goto done;
			*va_arg(ap, Real*) = v;
			s = e;
			break;
		}
		default:
			goto done;
		}
		stored++;
	}
done:
	va_end(ap);
	return stored;
}

}
