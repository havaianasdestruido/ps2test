#include "button_test.h"

#include <stddef.h>
#include <string.h>

static uint16_t ps2test_button_mask(Ps2TestButtonId id)
{
    switch (id) {
        case PS2BTN_SELECT:   return 0x0001u;
        case PS2BTN_L3:       return 0x0002u;
        case PS2BTN_R3:       return 0x0004u;
        case PS2BTN_START:    return 0x0008u;
        case PS2BTN_UP:       return 0x0010u;
        case PS2BTN_RIGHT:    return 0x0020u;
        case PS2BTN_DOWN:     return 0x0040u;
        case PS2BTN_LEFT:     return 0x0080u;
        case PS2BTN_L2:       return 0x0100u;
        case PS2BTN_R2:       return 0x0200u;
        case PS2BTN_L1:       return 0x0400u;
        case PS2BTN_R1:       return 0x0800u;
        case PS2BTN_TRIANGLE: return 0x1000u;
        case PS2BTN_CIRCLE:   return 0x2000u;
        case PS2BTN_CROSS:    return 0x4000u;
        case PS2BTN_SQUARE:   return 0x8000u;
        default:              return 0u;
    }
}

static uint8_t ps2test_pressure_for_button(const Ps2cPortState *snap, Ps2TestButtonId id, uint8_t *available)
{
    if (available) {
        *available = 0;
    }
    if (snap == NULL) {
        return 0;
    }
    if (!snap->valid || !snap->connected || !snap->pressure_supported || !snap->pressure_enabled) {
        return 0;
    }
    if (available) {
        *available = 1;
    }
    switch (id) {
        case PS2BTN_RIGHT:    return snap->raw_right_p;
        case PS2BTN_LEFT:     return snap->raw_left_p;
        case PS2BTN_UP:       return snap->raw_up_p;
        case PS2BTN_DOWN:     return snap->raw_down_p;
        case PS2BTN_TRIANGLE: return snap->raw_tri_p;
        case PS2BTN_CIRCLE:   return snap->raw_cir_p;
        case PS2BTN_CROSS:    return snap->raw_x_p;
        case PS2BTN_SQUARE:   return snap->raw_sqr_p;
        case PS2BTN_L1:       return snap->raw_l1_p;
        case PS2BTN_L2:       return snap->raw_l2_p;
        case PS2BTN_R1:       return snap->raw_r1_p;
        case PS2BTN_R2:       return snap->raw_r2_p;
        /* Select/Start/L3/R3 typically do not have pressure fields in standard padButtonStatus. */
        case PS2BTN_SELECT:
        case PS2BTN_START:
        case PS2BTN_L3:
        case PS2BTN_R3:
        default:
            if (available) {
                *available = 0;
            }
            return 0;
    }
}

static void ps2test_push_event(Ps2TestButtonTestState *st, const Ps2TestButtonEvent *ev)
{
    if (st == NULL || ev == NULL) {
        return;
    }
    st->events[st->head] = *ev;
    st->head = (uint16_t)((st->head + 1u) % PS2TEST_BTN_EVENT_LOG_MAX);
    if (st->count < PS2TEST_BTN_EVENT_LOG_MAX) {
        st->count++;
    }
}

void ps2test_button_test_init(Ps2TestButtonTestState *st)
{
    if (st == NULL) {
        return;
    }
    memset(st, 0, sizeof(*st));
    st->initialized = 1;
}

static uint8_t ps2test_btn_pressed(uint16_t raw_btns, Ps2TestButtonId id)
{
    uint16_t mask = ps2test_button_mask(id);
    if (mask == 0u) {
        return 0;
    }
    /* Active-low: bit 0 means pressed. */
    return ((raw_btns & mask) == 0u) ? 1u : 0u;
}

void ps2test_button_test_feed(Ps2TestButtonTestState *st, int port, const Ps2cPortState *snap, uint32_t delta_ms)
{
    uint8_t connected;
    uint8_t valid;
    int i;

    if (st == NULL || snap == NULL || port < 0 || port > 1) {
        return;
    }
    if (!st->initialized) {
        ps2test_button_test_init(st);
    }

    st->elapsed_ms += delta_ms;
    connected = (snap->connected && snap->valid) ? 1u : 0u;
    valid = snap->valid ? 1u : 0u;

    /* Connection/disconnection status events */
    if (st->prev_valid[port]) {
        if (st->prev_connected[port] && !connected) {
            Ps2TestButtonEvent ev;
            memset(&ev, 0, sizeof(ev));
            ev.elapsed_ms = st->elapsed_ms;
            ev.port = (uint8_t)port;
            ev.type = PS2BTN_EVT_DISCONNECTED;
            ev.raw_btns = snap->raw_btns;
            ps2test_push_event(st, &ev);
        } else if (!st->prev_connected[port] && connected) {
            Ps2TestButtonEvent ev;
            memset(&ev, 0, sizeof(ev));
            ev.elapsed_ms = st->elapsed_ms;
            ev.port = (uint8_t)port;
            ev.type = PS2BTN_EVT_CONNECTED;
            ev.raw_btns = snap->raw_btns;
            ps2test_push_event(st, &ev);
        }
    } else {
        /* First observation: report disconnected status if not connected (no fabricated readings). */
        if (!connected) {
            Ps2TestButtonEvent ev;
            memset(&ev, 0, sizeof(ev));
            ev.elapsed_ms = st->elapsed_ms;
            ev.port = (uint8_t)port;
            ev.type = PS2BTN_EVT_DISCONNECTED;
            ev.raw_btns = snap->raw_btns;
            ps2test_push_event(st, &ev);
        } else {
            Ps2TestButtonEvent ev;
            memset(&ev, 0, sizeof(ev));
            ev.elapsed_ms = st->elapsed_ms;
            ev.port = (uint8_t)port;
            ev.type = PS2BTN_EVT_CONNECTED;
            ev.raw_btns = snap->raw_btns;
            ps2test_push_event(st, &ev);
        }
    }

    if (connected) {
        for (i = 0; i < PS2BTN_COUNT; i++) {
            uint8_t now_pressed = ps2test_btn_pressed(snap->raw_btns, (Ps2TestButtonId)i);
            uint8_t prev_pressed = 0;
            uint8_t pressure_available = 0;
            uint8_t pressure = ps2test_pressure_for_button(snap, (Ps2TestButtonId)i, &pressure_available);

            if (st->prev_valid[port] && st->prev_connected[port]) {
                prev_pressed = ps2test_btn_pressed(st->prev_btns[port], (Ps2TestButtonId)i);
            } else {
                /* No prior connected baseline: do not emit false transitions. */
                prev_pressed = now_pressed;
            }

            if (st->prev_valid[port] && st->prev_connected[port] && now_pressed != prev_pressed) {
                Ps2TestButtonEvent ev;
                memset(&ev, 0, sizeof(ev));
                ev.elapsed_ms = st->elapsed_ms;
                ev.port = (uint8_t)port;
                ev.type = now_pressed ? PS2BTN_EVT_PRESS : PS2BTN_EVT_RELEASE;
                ev.button = (uint8_t)i;
                ev.pressed = now_pressed;
                ev.pressure_available = pressure_available;
                ev.pressure = pressure_available ? pressure : 0;
                ev.raw_btns = snap->raw_btns;
                ps2test_push_event(st, &ev);
            }

            /* Pressure change events only when pressure is available. */
            if (pressure_available) {
                if (st->prev_valid[port] && st->prev_connected[port] && st->prev_pressure_available[port][i]) {
                    if (pressure != st->prev_pressure[port][i]) {
                        Ps2TestButtonEvent ev;
                        memset(&ev, 0, sizeof(ev));
                        ev.elapsed_ms = st->elapsed_ms;
                        ev.port = (uint8_t)port;
                        ev.type = PS2BTN_EVT_PRESSURE;
                        ev.button = (uint8_t)i;
                        ev.pressed = now_pressed;
                        ev.pressure_available = 1;
                        ev.pressure = pressure; /* raw pressure from pad */
                        ev.raw_btns = snap->raw_btns;
                        ps2test_push_event(st, &ev);
                    }
                }
                st->prev_pressure_available[port][i] = 1;
                st->prev_pressure[port][i] = pressure;
            } else {
                st->prev_pressure_available[port][i] = 0;
                st->prev_pressure[port][i] = 0;
            }
        }
        st->prev_btns[port] = snap->raw_btns;
    } else {
        /* Disconnected/unavailable: no button/pressure fabrication; clear pressure availability tracking. */
        for (i = 0; i < PS2BTN_COUNT; i++) {
            st->prev_pressure_available[port][i] = 0;
            st->prev_pressure[port][i] = 0;
        }
        st->prev_btns[port] = snap->raw_btns;
    }

    st->prev_valid[port] = 1u; /* observed at least once */
    st->prev_connected[port] = connected;
    (void)valid;
}

#ifndef _MSC_VER
__attribute__((weak))
#endif
const Ps2TestButtonTestState *ps2test_active_button_state(void)
{
    return NULL;
}

uint16_t ps2test_button_test_count(const Ps2TestButtonTestState *st)
{
    if (st == NULL) {
        return 0;
    }
    return st->count;
}

int ps2test_button_test_get_event(const Ps2TestButtonTestState *st, uint16_t index, Ps2TestButtonEvent *out)
{
    uint16_t oldest;
    uint16_t pos;
    if (st == NULL || out == NULL) {
        return -1;
    }
    if (index >= st->count) {
        return -1;
    }
    oldest = (uint16_t)((st->head + PS2TEST_BTN_EVENT_LOG_MAX - st->count) % PS2TEST_BTN_EVENT_LOG_MAX);
    pos = (uint16_t)((oldest + index) % PS2TEST_BTN_EVENT_LOG_MAX);
    *out = st->events[pos];
    return 0;
}

