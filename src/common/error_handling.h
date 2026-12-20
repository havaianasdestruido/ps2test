#ifndef PS2TEST_ERROR_HANDLING_H
#define PS2TEST_ERROR_HANDLING_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    PS2T_OK = 0,
    PS2T_ERR_INVALID_ARG = 1,
    PS2T_ERR_OUT_OF_RANGE = 2,
    PS2T_ERR_NOT_READY = 3,
    PS2T_ERR_IO = 4,
    PS2T_ERR_OVERFLOW = 5
} ps2t_err_t;

/* Return a short human-readable string for a ps2t_err_t value. */
const char *ps2t_err_str(ps2t_err_t err);

#ifdef __cplusplus
}
#endif

#endif /* PS2TEST_ERROR_HANDLING_H */
