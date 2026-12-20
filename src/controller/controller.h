#ifndef PS2TEST_CONTROLLER_H
#define PS2TEST_CONTROLLER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Connection/state reporting for a single pad port (0 or 1). */
typedef enum {
    PS2C_CONN_NONE = 0,
    PS2C_CONN_FINDING = 1,
    PS2C_CONN_READY = 2,
    PS2C_CONN_ERROR = 3,
    PS2C_CONN_UNAVAILABLE = 4
} Ps2cConnState;

/*
 * Per-port controller state snapshot.
 * - Raw fields are preserved exactly as observed from libpad (struct padButtonStatus).
 * - If a reading is unavailable (disconnected, not ready, mode not supported/enabled),
 *   the corresponding "available" flags are 0 and value fields must be treated as
 *   unavailable (callers must not present them as measured). No fabricated values.
 */
typedef struct {
    uint8_t valid;              /* 1 if a valid recent read was obtained */
    uint8_t connected;          /* 1 if pad is connected and stable for reading */
    Ps2cConnState conn_state;   /* mapped pad connection/state */
    uint8_t pad_type;           /* pad type id when known; 0 if unknown/unavailable */

    uint8_t pressure_supported; /* 1 if pressure mode supported (detected) */
    uint8_t pressure_enabled;   /* 1 if pressure mode entered/enabled */

    /* Raw button bits from padButtonStatus.btns (exact raw field preserved). */
    uint16_t raw_btns;

    /* Raw analog axes from padButtonStatus (ljoy_h/ljoy_v/rjoy_h/rjoy_v style), 0..255. */
    uint8_t raw_lx;
    uint8_t raw_ly;
    uint8_t raw_rx;
    uint8_t raw_ry;

    /*
     * Raw pressure fields from padButtonStatus (*_p). Unavailable when
     * pressure_supported==0 or pressure_enabled==0 or not connected/valid:
     * in that case these bytes are marked unavailable by flags above; do not
     * present as measured.
     */
    uint8_t raw_right_p;
    uint8_t raw_left_p;
    uint8_t raw_up_p;
    uint8_t raw_down_p;
    uint8_t raw_tri_p;
    uint8_t raw_cir_p;
    uint8_t raw_x_p;
    uint8_t raw_sqr_p;
    uint8_t raw_l1_p;
    uint8_t raw_l2_p;
    uint8_t raw_r1_p;
    uint8_t raw_r2_p;

    /* Normalized axes derived from raw (kept for convenience); raw fields remain authoritative. */
    int16_t norm_lx; /* approx -128..127 */
    int16_t norm_ly;
    int16_t norm_rx;
    int16_t norm_ry;
} Ps2cPortState;

/* Initialize libpad (idempotent best-effort). Returns 0 on success, non-zero on failure/unavailable. */
int ps2c_init(void);

/* Open pad port (0 or 1). Returns 0 on success, non-zero on failure. */
int ps2c_open_port(int port);

/* Close pad port (0 or 1). Safe to call if not open. */
void ps2c_close_port(int port);

/* Close both ports and release controller-side resources held by this module. */
void ps2c_shutdown(void);

/* Poll/query libpad state for both ports and update internal snapshots. Call regularly (e.g. per frame). */
void ps2c_poll(void);

/* Copy latest snapshot for port (0 or 1). Returns 0 on success, non-zero if out is NULL or port invalid. */
int ps2c_get_state(int port, Ps2cPortState *out);

/* Attempt to detect and enable pressure mode for port (0 or 1). Returns 1 if enabled, 0 if not supported/unavailable. */
int ps2c_enable_pressure(int port);

#ifdef __cplusplus
}
#endif

#endif /* PS2TEST_CONTROLLER_H */
