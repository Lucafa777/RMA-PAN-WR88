/* Lets a build made on a recent Linux run on older ones, down to glibc 2.35 (Ubuntu 22.04, Debian 12).

   glibc 2.36 and 2.38 added new versions of these functions, and a build made there asks for them
   even though the old ones do the same job here. Nothing in this file is used on other systems. */
#if defined(__linux__) && defined(__x86_64__)

#include <features.h>

#if defined(__GLIBC__) && (__GLIBC__ > 2 || __GLIBC_MINOR__ >= 38)

#include <stdarg.h>
#include <stddef.h>

#define OLD(name) __asm__ (".symver old_" #name "," #name "@GLIBC_2.2.5")
#define LOCAL __attribute__ ((visibility ("hidden"), used))

OLD (fmod);
OLD (strtol);
OLD (strtoll);
OLD (strtoul);
OLD (vsscanf);

extern double old_fmod (double, double);
extern long old_strtol (const char*, char**, int);
extern long long old_strtoll (const char*, char**, int);
extern unsigned long old_strtoul (const char*, char**, int);
extern int old_vsscanf (const char*, const char*, va_list);
extern long getrandom (void*, size_t, unsigned int);

LOCAL double fmod (double x, double y)                                                  { return old_fmod (x, y); }
LOCAL long __isoc23_strtol (const char* s, char** end, int base)                        { return old_strtol (s, end, base); }
LOCAL long long __isoc23_strtoll (const char* s, char** end, int base)                  { return old_strtoll (s, end, base); }
LOCAL unsigned long __isoc23_strtoul (const char* s, char** end, int base)              { return old_strtoul (s, end, base); }

LOCAL int __isoc23_sscanf (const char* s, const char* format, ...)
{
    va_list args;
    va_start (args, format);
    const int result = old_vsscanf (s, format, args);
    va_end (args);
    return result;
}

LOCAL unsigned int arc4random (void)
{
    unsigned int value = 0;
    while (getrandom (&value, sizeof (value), 0) != (long) sizeof (value)) {}
    return value;
}

#endif
#endif
