/*
 * PS2 controller acquisition (libpad) for ports 0 and 1.
 * Raw readings preserved from struct padButtonStatus; unavailable marked via flags.
 */
#include "controller.h"
#include "button_test.h"
#include "../app/app.h"

#include <stddef.h>
#include <string.h>
#include <time.h>

#ifdef __PS2__
#include <libpad.h>
#endif

#define PS2C_MAX_PORTS 2

typedef struct {
    int opened;
    Ps2cPortState state;
#ifdef __PS2__
    struct padButtonStatus buttons;
    uint8_t pad_area[256] __attribute__((aligned(64)));
#endif
} Ps2cPortSlot;

static Ps2cPortSlot g_ports[PS2C_MAX_PORTS];
static Ps2TestButtonTestState g_btn_test;
static uint8_t g_pressure_attempted[PS2C_MAX_PORTS];
static uint32_t g_last_feed_ms;
static uint8_t g_last_feed_ms_valid;

static void ps2c_clear_state(Ps2cPortState *st)
{
    if (st == NULL) {
        return;
    }
    memset(st, 0, sizeof(*st));
    st->conn_state = PS2C_CONN_UNAVAILABLE;
    st->valid = 0;
    st->connected = 0;
}

static int16_t ps2c_norm_axis(uint8_t raw)
{
    /* raw 0..255 -> approx -128..127 */
    return (int16_t)((int)raw - 128);
}

static uint32_t ps2test_now_ms(void)
{
    clock_t c = clock();
    uint64_t cps = (uint64_t)CLOCKS_PER_SEC;
    if (c < 0 || cps == 0u) {
        return 0u;
    }
    return (uint32_t)(((uint64_t)c * 1000ull) / cps);
}

int ps2c_init(void)
{
#ifdef __PS2__
    /* padInit(0) returns 1 on success in PS2SDK; tolerate already-initialized case. */
    if (padInit(0) <= 0) {
        return -1;
    }
    return 0;
#else
    return 0;
#endif
}

int ps2c_open_port(int port)
{
    if (port < 0 || port >= PS2C_MAX_PORTS) {
        return -1;
    }
#ifdef __PS2__
    /* Open with module-owned aligned DMA buffer. */
    if (padPortOpen(port, 0, g_ports[port].pad_area) == 0) {
        /* Some environments may have opened already; continue and let polling report state. */
    }
#endif
    g_ports[port].opened = 1;
    ps2c_clear_state(&g_ports[port].state);
    g_ports[port].state.conn_state = PS2C_CONN_FINDING;
    g_pressure_attempted[port] = 0;
    return 0;
}

void ps2c_close_port(int port)
{
    if (port < 0 || port >= PS2C_MAX_PORTS) {
        return;
    }
#ifdef __PS2__
    padPortClose(port, 0);
#endif
    g_ports[port].opened = 0;
    ps2c_clear_state(&g_ports[port].state);
    g_pressure_attempted[port] = 0;
}

void ps2c_shutdown(void)
{
    ps2c_close_port(0);
    ps2c_close_port(1);
}

#ifdef __PS2__
static void ps2c_fill_from_pad(int port, Ps2cPortState *st)
{
    struct padButtonStatus *pb = &g_ports[port].buttons;
    int state;

    if (st == NULL) {
        return;
    }

    state = padGetState(port, 0);
    switch (state) {
        case PAD_STATE_DISCONN:
            st->conn_state = PS2C_CONN_NONE;
            st->connected = 0;
            st->valid = 0;
            break;
        case PAD_STATE_FINDPAD:
        case PAD_STATE_FINDCTP1:
            st->conn_state = PS2C_CONN_FINDING;
            st->connected = 0;
            st->valid = 0;
            break;
        case PAD_STATE_EXECCMD:
        case PAD_STATE_ERROR:
            st->conn_state = PS2C_CONN_ERROR;
            st->connected = 0;
            st->valid = 0;
            break;
        case PAD_STATE_STABLE:
            st->conn_state = PS2C_CONN_READY;
            st->connected = 1;
            break;
        default:
            st->conn_state = PS2C_CONN_UNAVAILABLE;
            st->connected = 0;
            st->valid = 0;
            break;
    }

    /* Try to read pad type when stable */
    if (st->connected) {
        int ptype = padInfoMode(port, 0, PAD_MODECURID, 0);
        if (ptype > 0) {
            st->pad_type = (uint8_t)ptype;
        } else {
            st->pad_type = 0;
        }

        /* Pressure mode detection */
        if (padInfoPressMode(port, 0) == 1) {
            st->pressure_supported = 1;
        } else {
            st->pressure_supported = 0;
            st->pressure_enabled = 0;
        }

        /* Read button/status */
        if (padRead(port, 0, pb) != 0) {
            st->valid = 1;
            /* Raw fields preserved exactly as in struct padButtonStatus */
            st->raw_btns = (uint16_t)pb->btns;
            st->raw_lx = pb->ljoy_h;
            st->raw_ly = pb->ljoy_v;
            st->raw_rx = pb->rjoy_h;
            st->raw_ry = pb->rjoy_v;

            if (st->pressure_enabled && st->pressure_supported) {
                st->raw_right_p = pb->right_p;
                st->raw_left_p = pb->left_p;
                st->raw_up_p = pb->up_p;
                st->raw_down_p = pb->down_p;
                st->raw_tri_p = pb->triangle_p;
                st->raw_cir_p = pb->circle_p;
                st->raw_x_p = pb->cross_p;
                st->raw_sqr_p = pb->square_p;
                st->raw_l1_p = pb->l1_p;
                st->raw_l2_p = pb->l2_p;
                st->raw_r1_p = pb->r1_p;
                st->raw_r2_p = pb->r2_p;
            } else {
                /* Mark pressure fields unavailable by zeroing and relying on flags;
                 * but we must not fabricate: set to 0 and flags indicate unavailable. */
                st->raw_right_p = 0;
                st->raw_left_p = 0;
                st->raw_up_p = 0;
                st->raw_down_p = 0;
                st->raw_tri_p = 0;
                st->raw_cir_p = 0;
                st->raw_x_p = 0;
                st->raw_sqr_p = 0;
                st->raw_l1_p = 0;
                st->raw_l2_p = 0;
                st->raw_r1_p = 0;
                st->raw_r2_p = 0;
            }

            st->norm_lx = ps2c_norm_axis(st->raw_lx);
            st->norm_ly = ps2c_norm_axis(st->raw_ly);
            st->norm_rx = ps2c_norm_axis(st->raw_rx);
            st->norm_ry = ps2c_norm_axis(st->raw_ry);
        } else {
            st->valid = 0;
            st->raw_right_p = 0;
            st->raw_left_p = 0;
            st->raw_up_p = 0;
            st->raw_down_p = 0;
            st->raw_tri_p = 0;
            st->raw_cir_p = 0;
            st->raw_x_p = 0;
            st->raw_sqr_p = 0;
            st->raw_l1_p = 0;
            st->raw_l2_p = 0;
            st->raw_r1_p = 0;
            st->raw_r2_p = 0;
        }
    } else {
        st->valid = 0;
        st->pad_type = 0;
        st->pressure_supported = 0;
        st->pressure_enabled = 0;
        st->raw_right_p = 0;
        st->raw_left_p = 0;
        st->raw_up_p = 0;
        st->raw_down_p = 0;
        st->raw_tri_p = 0;
        st->raw_cir_p = 0;
        st->raw_x_p = 0;
        st->raw_sqr_p = 0;
        st->raw_l1_p = 0;
        st->raw_l2_p = 0;
        st->raw_r1_p = 0;
        st->raw_r2_p = 0;
    }
}
#endif

static void ps2c_poll_port(int p)
{
    if (p < 0 || p >= PS2C_MAX_PORTS) {
        return;
    }
    if (!g_ports[p].opened) {
        ps2c_clear_state(&g_ports[p].state);
        g_ports[p].state.conn_state = PS2C_CONN_UNAVAILABLE;
        return;
    }
#ifdef __PS2__
    ps2c_fill_from_pad(p, &g_ports[p].state);
    /* Best-effort pressure mode enable when supported and not yet attempted. */
    if (g_ports[p].state.connected && g_ports[p].state.pressure_supported && !g_ports[p].state.pressure_enabled && !g_pressure_attempted[p]) {
        g_pressure_attempted[p] = 1;
        (void)ps2c_enable_pressure(p);
    }
    if (!g_ports[p].state.connected) {
        g_pressure_attempted[p] = 0;
    }
#else
    /* No PS2SDK available at compile time for host: mark unavailable, no fabrication. */
    ps2c_clear_state(&g_ports[p].state);
    g_ports[p].state.conn_state = PS2C_CONN_UNAVAILABLE;
#endif
}

void ps2c_poll(void)
{
    int p;
    for (p = 0; p < PS2C_MAX_PORTS; p++) {
        ps2c_poll_port(p);
    }
}

int ps2c_get_state(int port, Ps2cPortState *out)
{
    if (out == NULL || port < 0 || port >= PS2C_MAX_PORTS) {
        return -1;
    }
    *out = g_ports[port].state;
    return 0;
}

int ps2c_enable_pressure(int port)
{
    if (port < 0 || port >= PS2C_MAX_PORTS) {
        return 0;
    }
#ifdef __PS2__
    if (!g_ports[port].opened) {
        return 0;
    }
    if (padInfoPressMode(port, 0) != 1) {
        g_ports[port].state.pressure_supported = 0;
        g_ports[port].state.pressure_enabled = 0;
        return 0;
    }
    g_ports[port].state.pressure_supported = 1;
    if (padEnterPressMode(port, 0) == 1) {
        g_ports[port].state.pressure_enabled = 1;
        return 1;
    }
    g_ports[port].state.pressure_enabled = 0;
    return 0;
#else
    (void)port;
    return 0;
#endif
}

static void ps2test_padraw_clear(PS2TestPadRaw *raw)
{
    if (raw == NULL) {
        return;
    }
    raw->buttons = 0u;
    raw->lx = 0u;
    raw->ly = 0u;
    raw->rx = 0u;
    raw->ry = 0u;
}

static void ps2test_state_to_raw(const Ps2cPortState *st, PS2TestPadRaw *raw)
{
    if (raw == NULL) {
        return;
    }
    ps2test_padraw_clear(raw);
    if (st == NULL || !st->valid || !st->connected) {
        return;
    }
    raw->buttons = (uint32_t)st->raw_btns;
    raw->lx = st->raw_lx;
    raw->ly = st->raw_ly;
    raw->rx = st->raw_rx;
    raw->ry = st->raw_ry;
}

const Ps2TestButtonTestState *ps2test_active_button_state(void)
{
    return &g_btn_test;
}

void ps2test_controller_init(PS2TestAppState *state)
{
    int rc;

    ps2test_button_test_init(&g_btn_test);
    g_last_feed_ms = 0u;
    g_last_feed_ms_valid = 0u;
    g_pressure_attempted[0] = 0u;
    g_pressure_attempted[1] = 0u;

    rc = ps2c_init();
    if (rc != 0) {
        if (state != NULL) {
            app_set_pad_status(state, 0u);
        }
        return;
    }

    (void)ps2c_open_port(0);
    (void)ps2c_open_port(1);

    if (state != NULL) {
        state->pad_init_ok = 1u;
        app_mark_module(state, PS2TEST_MODULE_CONTROLLER);
        app_set_pad_status(state, 1u);
        /* Initial status is unknown until polled; mark as not connected/no fabricated readings. */
        state->pad_connected[0] = 0u;
        state->pad_connected[1] = 0u;
        ps2test_padraw_clear(&state->pad_raw[0]);
        ps2test_padraw_clear(&state->pad_raw[1]);
    }
}

void ps2test_controller_poll(uint8_t port, PS2TestPadRaw *raw, uint8_t *connected)
{
    Ps2cPortState st;
    int p = (int)port;

    if (raw != NULL) {
        ps2test_padraw_clear(raw);
    }
    if (connected != NULL) {
        *connected = 0u;
    }
    if (p < 0 || p >= PS2C_MAX_PORTS) {
        return;
    }

    /* Poll only this port so polling ports 0 and 1 stays 2 libpad calls/frame. */
    ps2c_poll_port(p);

    if (ps2c_get_state(p, &st) != 0) {
        return;
    }

    if (connected != NULL) {
        *connected = (uint8_t)((st.valid && st.connected) ? 1u : 0u);
    }
    ps2test_state_to_raw(&st, raw);
}

void ps2test_controller_feed(uint8_t port, const PS2TestPadRaw *raw, uint8_t connected)
{
    Ps2cPortState snap;
    uint32_t now;
    uint32_t delta;
    int p = (int)port;

    if (p < 0 || p >= PS2C_MAX_PORTS) {
        return;
    }

    now = ps2test_now_ms();
    if (!g_last_feed_ms_valid) {
        delta = 0u;
        g_last_feed_ms = now;
        g_last_feed_ms_valid = 1u;
    } else if (port == 0u) {
        delta = (now >= g_last_feed_ms) ? (now - g_last_feed_ms) : 0u;
        g_last_feed_ms = now;
    } else {
        /* Port 1 shares the same frame tick as port 0. */
        delta = 0u;
    }

    /* Prefer internal snapshot (includes pressure/conn_state) when available. */
    if (ps2c_get_state(p, &snap) != 0) {
        memset(&snap, 0, sizeof(snap));
        snap.conn_state = PS2C_CONN_UNAVAILABLE;
    }

    /* Ensure raw/connected passed by app are preserved in the snapshot used for logging. */
    if (raw != NULL) {
        snap.raw_btns = (uint16_t)(raw->buttons & 0xFFFFu);
        snap.raw_lx = raw->lx;
        snap.raw_ly = raw->ly;
        snap.raw_rx = raw->rx;
        snap.raw_ry = raw->ry;
    }
    snap.connected = connected ? 1u : 0u;
    snap.valid = connected ? 1u : 0u;
    if (!connected) {
        snap.conn_state = PS2C_CONN_NONE;
        snap.pressure_supported = 0u;
        snap.pressure_enabled = 0u;
    } else if (snap.conn_state == PS2C_CONN_NONE || snap.conn_state == PS2C_CONN_UNAVAILABLE) {
        snap.conn_state = PS2C_CONN_READY;
    }

    ps2test_button_test_feed(&g_btn_test, p, &snap, delta);
}
