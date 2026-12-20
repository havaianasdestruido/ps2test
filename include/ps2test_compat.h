#ifndef PS2TEST_COMPAT_H
#define PS2TEST_COMPAT_H

/* Old PS2SDK/newlib math.h (GCC 3.2) has no C99 isfinite macro. */
#ifndef isfinite
#define isfinite(x) (((x) == (x)) && ((x) < 1.0e30f) && ((x) > -1.0e30f))
#endif

#endif /* PS2TEST_COMPAT_H */
