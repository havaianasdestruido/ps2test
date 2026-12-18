#ifndef PS2TEST_VIBRATION_TEST_H
#define PS2TEST_VIBRATION_TEST_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* PS2 dualshock actuators are discovered via libpad (padInfoAct). This module
 * never assumes motor mapping: actuator roles/slots are derived only from
 * discovery results. When no actuator is discovered or the pad is not ready,
 * every control becomes a no-op and availability stays false (no fake output).
 */

#define PS2TEST_VIBRATION_MAX_PORTS      2u
#define PS2TEST_VIBRATION_MAX_ACTUATORS  6u

typedef enum {
    PS2TEST_VIB_ROLE_UNKNOWN = 0,
    PS2TEST_VIB_ROLE_SMALL, /* commonly on/off rumble */
    PS2TEST_VIB_ROLE_LARGE  /* commonly variable-strength rumble */
} PS2TestVibrationRole;

typedef enum {
    PS2TEST_VIB_MODE_IDLE = 0,
    PS2TEST_VIB_MODE_MANUAL,
    PS2TEST_VIB_MODE_PULSE,
    PS2TEST_VIB_MODE_SUSTAINED,
    PS2TEST_VIB_MODE_ALTERNATING,
    PS2TEST_VIB_MODE_REPEATED
} PS2TestVibrationMode;

typedef enum {
    PS2TEST_VIB_STATUS_NOT_INITIALIZED = 0,
    PS2TEST_VIB_STATUS_UNAVAILABLE,
    PS2TEST_VIB_STATUS_READY,
    PS2TEST_VIB_STATUS_ERROR
} PS2TestVibrationStatus;

typedef struct {
    uint8_t              discovered; /* 1 if padInfoAct reported this actuator */
    uint8_t              slot;       /* command/alignment slot (0..5) */
    uint8_t              info;       /* raw actuator type/info from padInfoAct */
    PS2TestVibrationRole role;       /* derived from info; UNKNOWN if unclear */
    uint8_t              commanded;  /* last command value sent to this slot */
} PS2TestVibrationActuator;

typedef struct {
    PS2TestVibrationStatus   status;
    uint8_t                  port;
    uint8_t                  actuator_count; /* discovered actuators (0..6) */
    PS2TestVibrationActuator actuators[PS2TEST_VIBRATION_MAX_ACTUATORS];
    uint8_t                  align[PS2TEST_VIBRATION_MAX_ACTUATORS]; /* padSetActAlign */
    uint8_t                  act[PS2TEST_VIBRATION_MAX_ACTUATORS];   /* padSetActDirect */
    PS2TestVibrationMode     mode;
    PS2TestVibrationRole     target_role;    /* role driven by pulse/sustain/repeat */
    uint8_t                  target_strength;/* strength driven by pulse/sustain/repeat */
    uint32_t                 mode_start_frame;
    uint32_t                 mode_last_frame;
    uint32_t                 mode_phase;      /* last applied phase (alternate/repeat) */
    uint8_t                  mode_needs_start;/* 1 = tick adopts frame_counter as start */
    uint16_t                 pulse_frames;
    uint16_t                 repeat_count;
    uint16_t                 repeat_remaining;
    uint16_t                 repeat_on_frames;
    uint16_t                 repeat_off_frames;
    uint8_t                  manual_small; /* requested manual command (0-255) */
    uint8_t                  manual_large; /* requested manual command (0-255) */
    uint8_t                  last_error;   /* module-local error code, 0=none */
} PS2TestVibrationState;

/* Lifecycle / discovery */
void ps2test_vibration_init(void);
int  ps2test_vibration_discover(uint8_t port); /* 0=ready, <0 unavailable/error */
void ps2test_vibration_reset_port(uint8_t port);

/* Availability / state (for UI display; never fabricated readings) */
int                            ps2test_vibration_is_available(uint8_t port);
PS2TestVibrationStatus         ps2test_vibration_get_status(uint8_t port);
const PS2TestVibrationState   *ps2test_vibration_get_state(uint8_t port);
uint8_t                        ps2test_vibration_actuator_count(uint8_t port);
const PS2TestVibrationActuator *ps2test_vibration_get_actuator(uint8_t port, uint8_t index);

/* Command display snapshot. Structured data only: labels/descriptions stay in
 * localization so no translated literal is embedded in rendering code. The UI
 * may read `commanded[i]` (last value actually sent to actuator i) alongside
 * `roles[i]` and `status` to present the live command state. */
typedef struct {
    PS2TestVibrationStatus status;
    PS2TestVibrationMode   mode;
    uint8_t                available;
    uint8_t                actuator_count;
    uint8_t                commanded[PS2TEST_VIBRATION_MAX_ACTUATORS];
    PS2TestVibrationRole   roles[PS2TEST_VIBRATION_MAX_ACTUATORS];
} PS2TestVibrationDisplay;

void ps2test_vibration_get_display(uint8_t port, PS2TestVibrationDisplay *out);

/* Independent controls. Values are clamped; unknown roles are no-ops. */
int  ps2test_vibration_set_small(uint8_t port, uint8_t value);
int  ps2test_vibration_set_large(uint8_t port, uint8_t value);
int  ps2test_vibration_set_actuator(uint8_t port, uint8_t actuator_index, uint8_t value);

/* Test modes. Tick must be called periodically (e.g. once per frame) to drive
 * timed patterns. Commands are applied via padSetActDirect when available. */
int  ps2test_vibration_start_pulse(uint8_t port, PS2TestVibrationRole role,
                                   uint8_t strength, uint16_t duration_frames);
int  ps2test_vibration_start_sustained(uint8_t port, PS2TestVibrationRole role,
                                       uint8_t strength);
int  ps2test_vibration_start_alternating(uint8_t port, uint8_t small_strength,
                                         uint8_t large_strength,
                                         uint16_t period_frames);
int  ps2test_vibration_start_repeated(uint8_t port, PS2TestVibrationRole role,
                                      uint8_t strength, uint16_t on_frames,
                                      uint16_t off_frames, uint16_t count);
void ps2test_vibration_tick(uint8_t port, uint32_t frame_counter);

/* Manual stop + guaranteed stop hook (also provided as strong app hook).
 * Both force every commanded actuator to zero and attempt the hardware write
 * even when the pad reports a non-ready state. */
void ps2test_vibration_stop_manual(uint8_t port);
void ps2test_vibration_stop(uint8_t port); /* strong ps2test_vibration_stop hook (app.h) */

#ifdef __cplusplus
}
#endif

#endif /* PS2TEST_VIBRATION_TEST_H */
