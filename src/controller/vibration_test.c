#include "vibration_test.h"

#include <stddef.h>
#include <string.h>

#ifdef __PS2__
#include <libpad.h>
#endif

/* Local error codes (kept internal; 0 means no error). */
#define PS2TEST_VIB_ERR_NONE        0u
#define PS2TEST_VIB_ERR_BAD_PORT    1u
#define PS2TEST_VIB_ERR_NOT_READY   2u
#define PS2TEST_VIB_ERR_NO_ACTUATOR 3u
#define PS2TEST_VIB_ERR_PAD_STATE   4u
#define PS2TEST_VIB_ERR_APPLY       5u

static PS2TestVibrationState g_vib[PS2TEST_VIBRATION_MAX_PORTS];
static uint8_t g_vib_initialized = 0u;

static void vib_sync_command_display(PS2TestVibrationState *st);

static int vib_valid_port(uint8_t port)
{
    return (port < PS2TEST_VIBRATION_MAX_PORTS) ? 1 : 0;
}

static PS2TestVibrationState *vib_state(uint8_t port)
{
    if (!vib_valid_port(port)) {
        return NULL;
    }
    return &g_vib[port];
}

static void vib_clear_commands(PS2TestVibrationState *st)
{
    uint8_t i;

    if (st == NULL) {
        return;
    }

    for (i = 0u; i < PS2TEST_VIBRATION_MAX_ACTUATORS; ++i) {
        st->act[i] = 0u;
        st->actuators[i].commanded = 0u;
    }
    st->manual_small = 0u;
    st->manual_large = 0u;
}

static PS2TestVibrationRole vib_role_from_info(uint8_t info)
{
    /* Role classification is derived from discovered actuator info, not from a
     * fixed actuator index/slot. Common DS2 convention: 0 = continuous/large,
     * 1 = small (on/off). Unknown values remain UNKNOWN so we do not guess. */
    if (info == 0u) {
        return PS2TEST_VIB_ROLE_LARGE;
    }
    if (info == 1u) {
        return PS2TEST_VIB_ROLE_SMALL;
    }
    return PS2TEST_VIB_ROLE_UNKNOWN;
}

static int vib_pad_ready(uint8_t port)
{
#ifdef __PS2__
    int state;

    state = padGetState((int)port, 0);
    if (state == PAD_STATE_STABLE || state == PAD_STATE_FINDCTP1) {
        return 1;
    }
    return 0;
#else
    (void)port;
    return 0;
#endif
}

static int vib_apply(PS2TestVibrationState *st)
{
#ifdef __PS2__
    int rc;

    if (st == NULL || !vib_valid_port(st->port)) {
        return -1;
    }
    if (st->status != PS2TEST_VIB_STATUS_READY) {
        st->last_error = PS2TEST_VIB_ERR_NOT_READY;
        return -1;
    }
    if (!vib_pad_ready(st->port)) {
        /* Do not leave motors commanded when pad state is not ready. */
        memset(st->act, 0, sizeof(st->act));
        vib_sync_command_display(st);
        st->status = PS2TEST_VIB_STATUS_ERROR;
        st->last_error = PS2TEST_VIB_ERR_PAD_STATE;
        return -1;
    }

    rc = padSetActDirect((int)st->port, 0, (char *)st->act);
    if (rc == 0) {
        st->last_error = PS2TEST_VIB_ERR_APPLY;
        st->status = PS2TEST_VIB_STATUS_ERROR;
        /* Best-effort safety: try to zero commands once more. */
        memset(st->act, 0, sizeof(st->act));
        vib_sync_command_display(st);
        (void)padSetActDirect((int)st->port, 0, (char *)st->act);
        return -1;
    }

    st->last_error = PS2TEST_VIB_ERR_NONE;
    return 0;
#else
    if (st != NULL) {
        st->last_error = PS2TEST_VIB_ERR_NOT_READY;
    }
    return -1;
#endif
}

static int vib_find_role_slot(const PS2TestVibrationState *st,
                              PS2TestVibrationRole role,
                              uint8_t *out_slot)
{
    uint8_t i;

    if (st == NULL || out_slot == NULL) {
        return 0;
    }
    for (i = 0u; i < st->actuator_count && i < PS2TEST_VIBRATION_MAX_ACTUATORS; ++i) {
        if (st->actuators[i].discovered && st->actuators[i].role == role) {
            *out_slot = st->actuators[i].slot;
            return 1;
        }
    }
    return 0;
}

static void vib_sync_command_display(PS2TestVibrationState *st)
{
    uint8_t i;

    if (st == NULL) {
        return;
    }
    for (i = 0u; i < st->actuator_count && i < PS2TEST_VIBRATION_MAX_ACTUATORS; ++i) {
        uint8_t slot = st->actuators[i].slot;
        if (slot < PS2TEST_VIBRATION_MAX_ACTUATORS) {
            st->actuators[i].commanded = st->act[slot];
        }
    }
}

static int vib_set_role_command(PS2TestVibrationState *st, PS2TestVibrationRole role,
                                uint8_t value)
{
    uint8_t slot;

    if (st == NULL) {
        return -1;
    }
    if (!vib_find_role_slot(st, role, &slot)) {
        return -1;
    }
    if (slot >= PS2TEST_VIBRATION_MAX_ACTUATORS) {
        return -1;
    }

    st->act[slot] = value;
    if (role == PS2TEST_VIB_ROLE_SMALL) {
        st->manual_small = value;
    } else if (role == PS2TEST_VIB_ROLE_LARGE) {
        st->manual_large = value;
    }
    vib_sync_command_display(st);
    return 0;
}

static void vib_all_off(PS2TestVibrationState *st)
{
    if (st == NULL) {
        return;
    }

    vib_clear_commands(st);
    st->mode = PS2TEST_VIB_MODE_IDLE;
    st->mode_start_frame = 0u;
    st->mode_phase = 0u;
    st->mode_needs_start = 0u;
    st->repeat_remaining = 0u;
    vib_sync_command_display(st);

    /* Best-effort hardware stop. Attempt the write even when the pad is not
     * ready: a disconnect or error must never leave a motor energized. Only
     * skip when this module never discovered actuators on the port (nothing
     * was ever commanded by us, and the pad library may be uninitialized). */
#ifdef __PS2__
    if (g_vib_initialized && vib_valid_port(st->port) && st->actuator_count > 0u) {
        (void)padSetActDirect((int)st->port, 0, (char *)st->act);
    }
#endif
}

void ps2test_vibration_init(void)
{
    uint8_t i;

    if (g_vib_initialized) {
        return;
    }

    memset(g_vib, 0, sizeof(g_vib));
    for (i = 0u; i < PS2TEST_VIBRATION_MAX_PORTS; ++i) {
        g_vib[i].port = i;
        g_vib[i].status = PS2TEST_VIB_STATUS_NOT_INITIALIZED;
        g_vib[i].mode = PS2TEST_VIB_MODE_IDLE;
    }
    g_vib_initialized = 1u;
}

void ps2test_vibration_reset_port(uint8_t port)
{
    PS2TestVibrationState *st = vib_state(port);

    if (st == NULL) {
        return;
    }

    /* Safety: attempt to stop before resetting state. */
    vib_all_off(st);

    memset(st, 0, sizeof(*st));
    st->port = port;
    st->status = PS2TEST_VIB_STATUS_NOT_INITIALIZED;
    st->mode = PS2TEST_VIB_MODE_IDLE;
}

int ps2test_vibration_discover(uint8_t port)
{
    PS2TestVibrationState *st;
#ifdef __PS2__
    int count;
    int i;
    int align_rc;
#endif

    if (!g_vib_initialized) {
        ps2test_vibration_init();
    }

    st = vib_state(port);
    if (st == NULL) {
        return -1;
    }

    /* Reset discovered state; stop any previous command on this port. */
    vib_all_off(st);
    memset(st->actuators, 0, sizeof(st->actuators));
    memset(st->align, 0xFF, sizeof(st->align));
    memset(st->act, 0, sizeof(st->act));
    st->actuator_count = 0u;
    st->mode = PS2TEST_VIB_MODE_IDLE;
    st->last_error = PS2TEST_VIB_ERR_NONE;

#ifdef __PS2__
    if (!vib_pad_ready(port)) {
        st->status = PS2TEST_VIB_STATUS_UNAVAILABLE;
        st->last_error = PS2TEST_VIB_ERR_PAD_STATE;
        return -1;
    }

    count = padInfoAct((int)port, 0, -1, 0);
    if (count <= 0) {
        st->status = PS2TEST_VIB_STATUS_UNAVAILABLE;
        st->last_error = PS2TEST_VIB_ERR_NO_ACTUATOR;
        return -1;
    }
    if (count > (int)PS2TEST_VIBRATION_MAX_ACTUATORS) {
        count = (int)PS2TEST_VIBRATION_MAX_ACTUATORS;
    }

    for (i = 0; i < count; ++i) {
        int info;
        uint8_t slot = (uint8_t)i;

        info = padInfoAct((int)port, 0, i, 0);
        st->actuators[i].discovered = 1u;
        st->actuators[i].slot = slot;
        st->actuators[i].info = (uint8_t)((info < 0) ? 0xFFu : (uint8_t)info);
        st->actuators[i].role = (info < 0) ? PS2TEST_VIB_ROLE_UNKNOWN
                                           : vib_role_from_info((uint8_t)info);
        st->actuators[i].commanded = 0u;
        /* Map discovered actuator index to its command slot. We do not assume a
         * role by index; only discovered actuators are mapped. */
        st->align[slot] = (uint8_t)i;
        st->act[slot] = 0u;
    }

    st->actuator_count = (uint8_t)count;

    /* Enable actuator command mode then align discovered actuators. */
    (void)padSetActDirect((int)port, 0, (char *)st->act);
    align_rc = padSetActAlign((int)port, 0, (char *)st->align);
    if (align_rc == 0) {
        st->status = PS2TEST_VIB_STATUS_ERROR;
        st->last_error = PS2TEST_VIB_ERR_APPLY;
        memset(st->act, 0, sizeof(st->act));
        (void)padSetActDirect((int)port, 0, (char *)st->act);
        return -1;
    }

    st->status = PS2TEST_VIB_STATUS_READY;
    st->mode = PS2TEST_VIB_MODE_IDLE;
    st->last_error = PS2TEST_VIB_ERR_NONE;
    return 0;
#else
    st->status = PS2TEST_VIB_STATUS_UNAVAILABLE;
    st->last_error = PS2TEST_VIB_ERR_PAD_STATE;
    return -1;
#endif
}

int ps2test_vibration_is_available(uint8_t port)
{
    const PS2TestVibrationState *st = vib_state(port);
    return (st != NULL && st->status == PS2TEST_VIB_STATUS_READY && st->actuator_count > 0u) ? 1 : 0;
}

PS2TestVibrationStatus ps2test_vibration_get_status(uint8_t port)
{
    const PS2TestVibrationState *st = vib_state(port);
    if (st == NULL) {
        return PS2TEST_VIB_STATUS_UNAVAILABLE;
    }
    return st->status;
}

const PS2TestVibrationState *ps2test_vibration_get_state(uint8_t port)
{
    return vib_state(port);
}

uint8_t ps2test_vibration_actuator_count(uint8_t port)
{
    const PS2TestVibrationState *st = vib_state(port);
    if (st == NULL) {
        return 0u;
    }
    return st->actuator_count;
}

const PS2TestVibrationActuator *ps2test_vibration_get_actuator(uint8_t port, uint8_t index)
{
    const PS2TestVibrationState *st = vib_state(port);
    if (st == NULL || index >= st->actuator_count || index >= PS2TEST_VIBRATION_MAX_ACTUATORS) {
        return NULL;
    }
    if (!st->actuators[index].discovered) {
        return NULL;
    }
    return &st->actuators[index];
}

int ps2test_vibration_set_actuator(uint8_t port, uint8_t actuator_index, uint8_t value)
{
    PS2TestVibrationState *st = vib_state(port);
    uint8_t slot;

    if (st == NULL || st->status != PS2TEST_VIB_STATUS_READY) {
        return -1;
    }
    if (actuator_index >= st->actuator_count || !st->actuators[actuator_index].discovered) {
        st->last_error = PS2TEST_VIB_ERR_NO_ACTUATOR;
        return -1;
    }

    slot = st->actuators[actuator_index].slot;
    if (slot >= PS2TEST_VIBRATION_MAX_ACTUATORS) {
        st->last_error = PS2TEST_VIB_ERR_NO_ACTUATOR;
        return -1;
    }

    st->mode = PS2TEST_VIB_MODE_MANUAL;
    st->act[slot] = value;
    if (st->actuators[actuator_index].role == PS2TEST_VIB_ROLE_SMALL) {
        st->manual_small = value;
    } else if (st->actuators[actuator_index].role == PS2TEST_VIB_ROLE_LARGE) {
        st->manual_large = value;
    }
    vib_sync_command_display(st);
    return vib_apply(st);
}

int ps2test_vibration_set_small(uint8_t port, uint8_t value)
{
    PS2TestVibrationState *st = vib_state(port);
    if (st == NULL || st->status != PS2TEST_VIB_STATUS_READY) {
        return -1;
    }
    if (vib_set_role_command(st, PS2TEST_VIB_ROLE_SMALL, value) != 0) {
        st->last_error = PS2TEST_VIB_ERR_NO_ACTUATOR;
        return -1;
    }
    st->mode = PS2TEST_VIB_MODE_MANUAL;
    return vib_apply(st);
}

int ps2test_vibration_set_large(uint8_t port, uint8_t value)
{
    PS2TestVibrationState *st = vib_state(port);
    if (st == NULL || st->status != PS2TEST_VIB_STATUS_READY) {
        return -1;
    }
    if (vib_set_role_command(st, PS2TEST_VIB_ROLE_LARGE, value) != 0) {
        st->last_error = PS2TEST_VIB_ERR_NO_ACTUATOR;
        return -1;
    }
    st->mode = PS2TEST_VIB_MODE_MANUAL;
    return vib_apply(st);
}

static int vib_mode_begin(PS2TestVibrationState *st, PS2TestVibrationMode mode,
                          uint32_t frame_counter)
{
    if (st == NULL || st->status != PS2TEST_VIB_STATUS_READY) {
        return -1;
    }
    st->mode = mode;
    st->mode_start_frame = 0u;
    st->mode_phase = 0u;
    (void)frame_counter;
    /* The start functions have no live frame counter here. The first tick
     * adopts its frame_counter as the pattern start so a busy frame count
     * cannot make a newly started pattern look already expired. */
    st->mode_needs_start = 1u;
    return 0;
}

int ps2test_vibration_start_pulse(uint8_t port, PS2TestVibrationRole role,
                                  uint8_t strength, uint16_t duration_frames)
{
    PS2TestVibrationState *st = vib_state(port);
    uint8_t slot;

    if (st == NULL || st->status != PS2TEST_VIB_STATUS_READY) {
        return -1;
    }
    if (!vib_find_role_slot(st, role, &slot)) {
        st->last_error = PS2TEST_VIB_ERR_NO_ACTUATOR;
        return -1;
    }
    if (duration_frames == 0u) {
        duration_frames = 1u;
    }

    vib_clear_commands(st);
    (void)vib_mode_begin(st, PS2TEST_VIB_MODE_PULSE, st->mode_last_frame);
    st->pulse_frames = duration_frames;
    st->target_role = role;
    st->target_strength = strength;
    st->act[slot] = strength;
    if (role == PS2TEST_VIB_ROLE_SMALL) {
        st->manual_small = strength;
    } else {
        st->manual_large = strength;
    }
    vib_sync_command_display(st);
    return vib_apply(st);
}

int ps2test_vibration_start_sustained(uint8_t port, PS2TestVibrationRole role,
                                      uint8_t strength)
{
    PS2TestVibrationState *st = vib_state(port);
    uint8_t slot;

    if (st == NULL || st->status != PS2TEST_VIB_STATUS_READY) {
        return -1;
    }
    if (!vib_find_role_slot(st, role, &slot)) {
        st->last_error = PS2TEST_VIB_ERR_NO_ACTUATOR;
        return -1;
    }

    vib_clear_commands(st);
    (void)vib_mode_begin(st, PS2TEST_VIB_MODE_SUSTAINED, st->mode_last_frame);
    st->target_role = role;
    st->target_strength = strength;
    st->act[slot] = strength;
    if (role == PS2TEST_VIB_ROLE_SMALL) {
        st->manual_small = strength;
    } else {
        st->manual_large = strength;
    }
    vib_sync_command_display(st);
    return vib_apply(st);
}

int ps2test_vibration_start_alternating(uint8_t port, uint8_t small_strength,
                                        uint8_t large_strength,
                                        uint16_t period_frames)
{
    PS2TestVibrationState *st = vib_state(port);
    uint8_t small_slot;
    uint8_t large_slot;

    if (st == NULL || st->status != PS2TEST_VIB_STATUS_READY) {
        return -1;
    }
    if (!vib_find_role_slot(st, PS2TEST_VIB_ROLE_SMALL, &small_slot) ||
        !vib_find_role_slot(st, PS2TEST_VIB_ROLE_LARGE, &large_slot)) {
        st->last_error = PS2TEST_VIB_ERR_NO_ACTUATOR;
        return -1;
    }
    if (period_frames == 0u) {
        period_frames = 1u;
    }

    vib_clear_commands(st);
    (void)vib_mode_begin(st, PS2TEST_VIB_MODE_ALTERNATING, st->mode_last_frame);
    st->pulse_frames = period_frames;
    st->manual_small = small_strength;
    st->manual_large = large_strength;
    /* Start phase: small on, large off. Tick alternates from there. */
    st->act[small_slot] = small_strength;
    st->act[large_slot] = 0u;
    vib_sync_command_display(st);
    return vib_apply(st);
}

int ps2test_vibration_start_repeated(uint8_t port, PS2TestVibrationRole role,
                                     uint8_t strength, uint16_t on_frames,
                                     uint16_t off_frames, uint16_t count)
{
    PS2TestVibrationState *st = vib_state(port);
    uint8_t slot;

    if (st == NULL || st->status != PS2TEST_VIB_STATUS_READY) {
        return -1;
    }
    if (!vib_find_role_slot(st, role, &slot)) {
        st->last_error = PS2TEST_VIB_ERR_NO_ACTUATOR;
        return -1;
    }
    if (count == 0u) {
        count = 1u;
    }
    if (on_frames == 0u) {
        on_frames = 1u;
    }

    vib_clear_commands(st);
    (void)vib_mode_begin(st, PS2TEST_VIB_MODE_REPEATED, st->mode_last_frame);
    st->mode_phase = 1u; /* starts in the ON phase */
    st->repeat_count = count;
    st->repeat_remaining = count;
    st->repeat_on_frames = on_frames;
    st->repeat_off_frames = off_frames;
    st->pulse_frames = on_frames;
    st->target_role = role;
    st->target_strength = strength;
    st->manual_small = (role == PS2TEST_VIB_ROLE_SMALL) ? strength : 0u;
    st->manual_large = (role == PS2TEST_VIB_ROLE_LARGE) ? strength : 0u;
    st->act[slot] = strength;
    vib_sync_command_display(st);
    return vib_apply(st);
}

/* Repeated mode: on/off cycles for a fixed count, then all off. Only writes
 * the pad when the on/off phase changes. */
static void vib_tick_repeated(PS2TestVibrationState *st, uint32_t elapsed)
{
    uint32_t on;
    uint32_t off;
    uint32_t cycle;
    uint32_t index;
    uint8_t slot;
    uint8_t is_on;

    if (st == NULL) {
        return;
    }
    on = (uint32_t)st->repeat_on_frames;
    off = (uint32_t)st->repeat_off_frames;
    cycle = on + off;
    if (cycle == 0u) {
        vib_all_off(st);
        st->repeat_remaining = 0u;
        return;
    }

    index = elapsed / cycle;
    if (index >= (uint32_t)st->repeat_count) {
        vib_all_off(st);
        st->repeat_remaining = 0u;
        return;
    }

    st->repeat_remaining = (uint16_t)((uint32_t)st->repeat_count - index);
    is_on = (uint8_t)(((elapsed % cycle) < on) ? 1u : 0u);
    if (is_on != (uint8_t)(st->mode_phase & 1u)) {
        st->mode_phase = is_on;
        if (vib_find_role_slot(st, st->target_role, &slot)) {
            st->act[slot] = (uint8_t)(is_on ? st->target_strength : 0u);
            vib_sync_command_display(st);
            (void)vib_apply(st);
        }
    }
}

/* Drive timed patterns once per frame. frame_counter is monotonic (uint32 wrap
 * is handled by unsigned subtraction). A non-ready pad is treated as a
 * disconnect: motors are stopped and the port is marked unavailable until it
 * is rediscovered. */
void ps2test_vibration_tick(uint8_t port, uint32_t frame_counter)
{
    PS2TestVibrationState *st = vib_state(port);
    uint32_t elapsed;
    uint32_t period;
    uint32_t phase;
    uint8_t small_slot;
    uint8_t large_slot;
    uint8_t wrote;

    if (st == NULL) {
        return;
    }
    st->mode_last_frame = frame_counter;

    if (st->status != PS2TEST_VIB_STATUS_READY) {
        return;
    }
    if (!vib_pad_ready(port)) {
        vib_all_off(st);
        st->status = PS2TEST_VIB_STATUS_UNAVAILABLE;
        st->last_error = PS2TEST_VIB_ERR_PAD_STATE;
        return;
    }
    if (st->mode_needs_start) {
        st->mode_start_frame = frame_counter;
        st->mode_needs_start = 0u;
        return;
    }

    elapsed = frame_counter - st->mode_start_frame;

    switch (st->mode) {
    case PS2TEST_VIB_MODE_PULSE:
        if (elapsed >= (uint32_t)st->pulse_frames) {
            vib_all_off(st);
        }
        break;

    case PS2TEST_VIB_MODE_SUSTAINED:
        /* Held until an explicit stop, disconnect, or error. */
        break;

    case PS2TEST_VIB_MODE_ALTERNATING:
        period = (uint32_t)st->pulse_frames;
        if (period == 0u) {
            period = 1u;
        }
        phase = elapsed / period;
        if (phase != st->mode_phase) {
            st->mode_phase = phase;
            wrote = 0u;
            if (vib_find_role_slot(st, PS2TEST_VIB_ROLE_SMALL, &small_slot)) {
                st->act[small_slot] = ((phase & 1u) != 0u) ? 0u : st->manual_small;
                wrote = 1u;
            }
            if (vib_find_role_slot(st, PS2TEST_VIB_ROLE_LARGE, &large_slot)) {
                st->act[large_slot] = ((phase & 1u) != 0u) ? st->manual_large : 0u;
                wrote = 1u;
            }
            if (wrote != 0u) {
                vib_sync_command_display(st);
                (void)vib_apply(st);
            }
        }
        break;

    case PS2TEST_VIB_MODE_REPEATED:
        vib_tick_repeated(st, elapsed);
        break;

    default:
        break;
    }
}

/* User-initiated stop. Keeps availability/status intact so the port can be
 * driven again, but forces every commanded value to zero. */
void ps2test_vibration_stop_manual(uint8_t port)
{
    PS2TestVibrationState *st = vib_state(port);

    if (st == NULL) {
        return;
    }
    vib_all_off(st);
}

/* Strong definition of the core hook declared in src/app/app.h. Called on
 * disconnect and at shutdown; also call on error. Never leaves a motor
 * commanded, even when pad state is not ready. */
void ps2test_vibration_stop(uint8_t port)
{
    ps2test_vibration_stop_manual(port);
}

/* Structured command display snapshot. No literal labels are produced here;
 * localization owns all user-facing strings. */
void ps2test_vibration_get_display(uint8_t port, PS2TestVibrationDisplay *out)
{
    const PS2TestVibrationState *st = vib_state(port);
    uint8_t i;

    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    if (st == NULL) {
        return;
    }

    out->status = st->status;
    out->mode = st->mode;
    out->available = (uint8_t)ps2test_vibration_is_available(port);
    out->actuator_count = st->actuator_count;
    for (i = 0u; i < st->actuator_count && i < PS2TEST_VIBRATION_MAX_ACTUATORS; ++i) {
        out->commanded[i] = st->actuators[i].commanded;
        out->roles[i] = st->actuators[i].role;
    }
}
