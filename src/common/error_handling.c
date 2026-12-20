#include "error_handling.h"

const char *ps2t_err_str(ps2t_err_t err)
{
    switch (err) {
    case PS2T_OK:
        return "ok";
    case PS2T_ERR_INVALID_ARG:
        return "invalid argument";
    case PS2T_ERR_OUT_OF_RANGE:
        return "out of range";
    case PS2T_ERR_NOT_READY:
        return "not ready";
    case PS2T_ERR_IO:
        return "io error";
    case PS2T_ERR_OVERFLOW:
        return "overflow";
    default:
        return "unknown error";
    }
}
