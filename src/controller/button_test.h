#ifndef PS2TEST_BUTTON_TEST_H
#define PS2TEST_BUTTON_TEST_H

#include <stdint.h>

#include "controller.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PS2TEST_BTN_EVENT_LOG_MAX 64

/* Standard digital buttons tracked (bit positions correspond to common PS2 pad mask). */
typedef enum {
    PS2BTN_SELECT   = 0,
    PS2BTN_L3       = 1,
    PS2BTN_R3       = 2,
    PS2BTN_START    = 3,
    PS2BTN_UP       = 4,
    PS2BTN_RIGHT    = 5,
    PS2BTN_DOWN     = 6,
    PS2BTN_LEFT     = 7,
    PS2BTN_L2       = 8,
    PS2BTN_R2       = 9,
    PS2BTN_L1       = 10,
    PS2BTN_R1       = 11,
    PS2BTN_TRIANGLE = 12,
    PS2BTN_CIRCLE   = 13,
    PS2BTN_CROSS    = 14,
    PS2BTN_SQUARE   = 15,
    PS2BTN_COUNT    = 16
} Ps2TestButtonId;

typedef enum {
    PS2BTN_EVT_NONE = 0,
    PS2BTN_EVT_PRESS = 1,          /* digital transition: released -> pressed */
    PS2BTN_EVT_RELEASE = 2,        /* digital transition: pressed -> released */
    PS2BTN_EVT_PRESSURE = 3,       /* pressure value changed (when pressure available) */
    PS2BTN_EVT_DISCONNECTED = 4,   /* port became unavailable/disconnected */
    PS2BTN_EVT_CONNECTED = 5       /* port became connected/ready */
} Ps2TestButtonEventType;

typedef struct {
    uint32_t elapsed_ms;           /* elapsed time since test start/reset */
    uint8_t port;                  /* 0 or 1 */
    Ps2TestButtonEventType type;
    uint8_t button;                /* Ps2TestButtonId, valid for PRESS/RELEASE/PRESSURE */
    uint8_t pressed;               /* 1 if pressed at event time (digital) */
    uint8_t pressure_available;    /* 1 if pressure value is available */
    uint8_t pressure;              /* raw pressure 0..255 when available, else 0 (unavailable) */
    uint16_t raw_btns;             /* raw btns field from snapshot (preserved) */
} Ps2TestButtonEvent;

typedef struct {
    uint32_t elapsed_ms;
    uint8_t initialized;
    uint8_t prev_valid[2];
    uint8_t prev_connected[2];
    uint16_t prev_btns[2];
    uint8_t prev_pressure_available[2][PS2BTN_COUNT];
    uint8_t prev_pressure[2][PS2BTN_COUNT];
    uint16_t count;
    uint16_t head; /* next write index */
    Ps2TestButtonEvent events[PS2TEST_BTN_EVENT_LOG_MAX];
} Ps2TestButtonTestState;

/* Reset/initialize test state. */
void ps2test_button_test_init(Ps2TestButtonTestState *st);

/*
 * Feed one polled port snapshot into button test.
 * delta_ms: milliseconds elapsed since previous feed call (for this test timeline).
 * Detects digital state transitions, pressure change events, and connected/disconnected status.
 * Does not fabricate readings; uses raw fields from Ps2cPortState.
 */
void ps2test_button_test_feed(Ps2TestButtonTestState *st, int port, const Ps2cPortState *snap, uint32_t delta_ms);

/* Read-only pointer to the active button-test state used by controller.c. */
const Ps2TestButtonTestState *ps2test_active_button_state(void);

/* Number of events stored (saturates at log max; newest events are kept in ring). */
uint16_t ps2test_button_test_count(const Ps2TestButtonTestState *st);

/* Get event by index from oldest (0) to newest (count-1). Returns 0 on success. */
int ps2test_button_test_get_event(const Ps2TestButtonTestState *st, uint16_t index, Ps2TestButtonEvent *out);

#ifdef __cplusplus
}
#endif

#endif /* PS2TEST_BUTTON_TEST_H */
