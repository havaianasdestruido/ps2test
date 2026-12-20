#include "../app/app.h"
#include "../app/settings.h"
#include "../controller/controller.h"
#include "../controller/button_test.h"
#include "../controller/analog_test.h"
#include "../controller/circle_test.h"
#include "../controller/vibration_test.h"
#include "../localization/localization.h"
#include "../storage/storage_app.h"
#include "renderer.h"
#include "controller_diagram.h"
#include "analog_visualization.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

#define C_BG      0x080B12FFu
#define C_PANEL   0x111A28FFu
#define C_BORDER  0x2A4A6AFFu
#define C_TEXT    0xDCE8F5FFu
#define C_DIM     0x7C90A8FFu
#define C_ACCENT  0x00D0FFFFu
#define C_WARN    0xFFB000FFu
#define C_BAD     0xFF4040FFu
#define C_GOOD    0x40E070FFu

#define PAD_SELECT 0x0001u
#define PAD_L3     0x0002u
#define PAD_R3     0x0004u
#define PAD_START  0x0008u
#define PAD_UP     0x0010u
#define PAD_RIGHT  0x0020u
#define PAD_DOWN   0x0040u
#define PAD_LEFT   0x0080u
#define PAD_L2     0x0100u
#define PAD_R2     0x0200u
#define PAD_L1     0x0400u
#define PAD_R1     0x0800u
#define PAD_TRIANGLE 0x1000u
#define PAD_CIRCLE 0x2000u
#define PAD_CROSS  0x4000u
#define PAD_SQUARE 0x8000u

typedef struct {
    analog_viz_trail_t trail[2];
    ps2t_circle_trajectory_t circle[2];
    ps2t_circle_metrics_t metrics[2];
    uint8_t circle_recording[2];
    uint32_t prev_buttons;
    uint8_t prev_lx[2];
    uint8_t prev_ly[2];
    uint8_t prev_rx[2];
    uint8_t prev_ry[2];
    uint8_t inited;
} GraphicsRuntime;

static GraphicsRuntime g_gfx;

static void pressed_bits(uint32_t now, uint32_t *pressed)
{
    *pressed = (~now) & g_gfx.prev_buttons;
    g_gfx.prev_buttons = now;
}

static float deadzone_value(const PS2TestAppState *state)
{
    return (float)settings_deadzone_percent(&state->settings) / 100.0f;
}

static void text(int x, int y, const char *s, uint32_t color)
{
    renderer_draw_text_utf8(x, y, s, color);
}

static void textf(int x, int y, uint32_t color, const char *fmt, ...)
{
    char buf[128];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    text(x, y, buf, color);
}

static const char *tr(uint16_t id)
{
    const char *s = ps2test_localize(id);
    return (s != NULL && s[0] != '\0') ? s : "?";
}

static void draw_header(const PS2TestAppState *state)
{
    uint16_t ids[8];
    int i;
    int x = 12;
    ids[PS2TEST_SCREEN_CONTROLLER] = LOC_STR_CONTROLLER_TITLE;
    ids[PS2TEST_SCREEN_BUTTONS] = LOC_STR_CONTROLLER_BUTTONS;
    ids[PS2TEST_SCREEN_ANALOG] = LOC_STR_CONTROLLER_ANALOG_LEFT;
    ids[PS2TEST_SCREEN_CIRCLE] = LOC_STR_RESULTS_CIRCLE;
    ids[PS2TEST_SCREEN_VIBRATION] = LOC_STR_VIBRATION_TITLE;
    ids[PS2TEST_SCREEN_STORAGE] = LOC_STR_STORAGE_TITLE;
    ids[PS2TEST_SCREEN_SETTINGS] = LOC_STR_SETTINGS_TITLE;
    ids[PS2TEST_SCREEN_HELP] = LOC_STR_HELP_TITLE;
    renderer_fill_rect(0, 0, 640, 24, C_PANEL);
    renderer_draw_line(0, 24, 639, 24, C_BORDER);
    for (i = 0; i < 8; ++i) {
        uint32_t color = (i == (int)state->screen) ? C_ACCENT : C_DIM;
        text(x, 8, tr(ids[i]), color);
        x += 78;
    }
}

static void draw_status_bar(const PS2TestAppState *state)
{
    uint8_t port = settings_port(&state->settings);
    textf(12, 420, C_DIM, "%s %d: %s", tr(LOC_STR_APP_PORT), (int)port + 1,
          state->pad_connected[port] ? tr(LOC_STR_APP_CONNECTED) : tr(LOC_STR_APP_DISCONNECTED));
    text(360, 420, tr(LOC_STR_APP_EXIT_HINT), C_DIM);
}

static void analog_sample_for(const PS2TestAppState *state, uint8_t port,
                              ps2t_analog_sample_t *lx, ps2t_analog_sample_t *rx)
{
    float dz = deadzone_value(state);
    ps2t_analog_sample_build(lx, state->pad_raw[port].lx, state->pad_raw[port].ly,
                             PS2T_ANALOG_RAW_CENTER, PS2T_ANALOG_RAW_CENTER, dz);
    ps2t_analog_sample_build(rx, state->pad_raw[port].rx, state->pad_raw[port].ry,
                             PS2T_ANALOG_RAW_CENTER, PS2T_ANALOG_RAW_CENTER, dz);
}

static void draw_analog_panel(const PS2TestAppState *state, uint8_t port)
{
    ps2t_analog_sample_t lx, rx;
    analog_viz_stick_t stick;
    int left_x = 26;
    int right_x = 350;
    int y = 56;
    int half = 88;

    analog_sample_for(state, port, &lx, &rx);
    memset(&stick, 0, sizeof(stick));
    stick.deadzone = deadzone_value(state);

    stick.nx = lx.nx; stick.ny = -lx.ny; stick.deviation = 0.0f;
    analog_visualization_draw_stick(left_x, y, half, &stick, &g_gfx.trail[0]);
    stick.nx = rx.nx; stick.ny = -rx.ny;
    analog_visualization_draw_stick(right_x, y, half, &stick, &g_gfx.trail[1]);

    text(left_x, y + half * 2 + 8, tr(LOC_STR_CONTROLLER_ANALOG_LEFT), C_ACCENT);
    text(right_x, y + half * 2 + 8, tr(LOC_STR_CONTROLLER_ANALOG_RIGHT), C_ACCENT);

    textf(left_x, y + half * 2 + 24, C_TEXT,
          "%s L %3d %3d  N %.2f %.2f", tr(LOC_STR_CONTROLLER_RAW),
          (int)lx.raw_x, (int)lx.raw_y, lx.nx, lx.ny);
    textf(left_x, y + half * 2 + 38, C_DIM,
          "R %.2f  A %.0f deg", lx.magnitude, lx.angle_rad * 57.2958f);
    textf(right_x, y + half * 2 + 24, C_TEXT,
          "%s R %3d %3d  N %.2f %.2f", tr(LOC_STR_CONTROLLER_RAW),
          (int)rx.raw_x, (int)rx.raw_y, rx.nx, rx.ny);
    textf(right_x, y + half * 2 + 38, C_DIM,
          "R %.2f  A %.0f deg", rx.magnitude, rx.angle_rad * 57.2958f);
}

static void screen_controller(const PS2TestAppState *state)
{
    uint8_t port = settings_port(&state->settings);
    draw_analog_panel(state, port);
    if (state->settings.show_raw_values) {
        textf(12, 390, C_DIM, "RAW L %u,%u R %u,%u",
              state->pad_raw[port].lx, state->pad_raw[port].ly,
              state->pad_raw[port].rx, state->pad_raw[port].ry);
    }
}

static void screen_buttons(const PS2TestAppState *state)
{
    uint8_t port = settings_port(&state->settings);
    uint32_t mask = 0;
    Ps2cPortState ps;
    const Ps2TestButtonTestState *bt;
    uint16_t i;
    int n = 0;

    static const uint32_t bits[16] = {
        PAD_SELECT, PAD_L3, PAD_R3, PAD_START, PAD_UP, PAD_RIGHT, PAD_DOWN, PAD_LEFT,
        PAD_L2, PAD_R2, PAD_L1, PAD_R1, PAD_TRIANGLE, PAD_CIRCLE, PAD_CROSS, PAD_SQUARE
    };
    for (i = 0; i < 16; ++i) {
        if ((state->pad_raw[port].buttons & bits[i]) == 0u) mask |= (1u << i);
    }
    controller_diagram_draw(20, 50, &(controller_diagram_state_t){ mask }, C_BORDER, C_ACCENT);

    if (ps2c_get_state((int)port, &ps) == 0 && ps.pressure_enabled) {
        textf(380, 60, C_TEXT, "PRESSURE %s", "DS2");
        textf(380, 76, C_DIM, "T%3u O%3u X%3u S%3u",
              ps.raw_tri_p, ps.raw_cir_p, ps.raw_x_p, ps.raw_sqr_p);
        textf(380, 92, C_DIM, "D%3u L%3u R%3u U%3u",
              ps.raw_down_p, ps.raw_left_p, ps.raw_right_p, ps.raw_up_p);
    } else {
        text(380, 60, tr(LOC_STR_CONTROLLER_UNAVAILABLE), C_DIM);
    }

    bt = ps2test_active_button_state();
    if (bt != NULL) {
        uint16_t count = ps2test_button_test_count(bt);
        uint16_t start = count > 10 ? (uint16_t)(count - 10) : 0;
        text(380, 120, tr(LOC_STR_CONTROLLER_BUTTONS), C_ACCENT);
        for (i = start; i < count && n < 10; ++i, ++n) {
            Ps2TestButtonEvent ev;
            if (ps2test_button_test_get_event(bt, i, &ev) != 0) continue;
            textf(380, 136 + n * 14, C_DIM, "%5u P%d E%d B%d V%3u",
                  ev.elapsed_ms, (int)ev.port, (int)ev.type,
                  (int)ev.button, (unsigned)ev.pressure);
        }
    }
}

static void screen_analog(const PS2TestAppState *state)
{
    uint8_t port = settings_port(&state->settings);
    ps2t_analog_sample_t lx, rx;
    static ps2t_analog_drift_stats_t dl, dr;
    float ox, oy, sx, sy;
    analog_sample_for(state, port, &lx, &rx);
    ps2t_analog_drift_add(&dl, lx.nx, lx.ny);
    ps2t_analog_drift_add(&dr, rx.nx, rx.ny);
    ps2t_analog_drift_finalize(&dl, &ox, &oy, &sx, &sy);
    text(20, 50, tr(LOC_STR_RESULTS_DRIFT), C_ACCENT);
    textf(20, 76, C_TEXT, "L offset %.3f %.3f  sigma %.3f %.3f n=%u",
          ox, oy, sx, sy, (unsigned)dl.count);
    ps2t_analog_drift_finalize(&dr, &ox, &oy, &sx, &sy);
    textf(20, 100, C_TEXT, "R offset %.3f %.3f  sigma %.3f %.3f n=%u",
          ox, oy, sx, sy, (unsigned)dr.count);
    text(20, 140, tr(LOC_STR_SETTINGS_RAW_VALUES), C_DIM);
    textf(20, 160, C_DIM, "Deadzone %u%%", (unsigned)settings_deadzone_percent(&state->settings));
    draw_analog_panel(state, port);
}

static void screen_circle(const PS2TestAppState *state)
{
    uint8_t port = settings_port(&state->settings);
    ps2t_circle_metrics_t *m = &g_gfx.metrics[port];
    ps2t_circle_trajectory_t *t = &g_gfx.circle[port];
    uint16_t i;
    int cx = 180, cy = 226, r = 150;

    renderer_draw_rect(cx - r, cy - r, r * 2, r * 2, C_BORDER);
    renderer_draw_circle(cx, cy, r, C_DIM);
    renderer_draw_line(cx - r, cy, cx + r, cy, C_BORDER);
    renderer_draw_line(cx, cy - r, cx, cy + r, C_BORDER);
    for (i = 1; i < t->count; ++i) {
        int x1 = cx + (int)(t->samples[i - 1].x * (float)r);
        int y1 = cy - (int)(t->samples[i - 1].y * (float)r);
        int x2 = cx + (int)(t->samples[i].x * (float)r);
        int y2 = cy - (int)(t->samples[i].y * (float)r);
        uint32_t col = C_ACCENT;
        uint16_t k;
        for (k = 0; k < m->segment_count; ++k) {
            if (i >= m->segments[k].start_index && i <= m->segments[k].end_index) {
                col = (m->segments[k].max_deviation > 0.2f) ? C_BAD : C_WARN;
                break;
            }
        }
        renderer_draw_line(x1, y1, x2, y2, col);
    }
    text(360, 60, tr(LOC_STR_RESULTS_CIRCLE), C_ACCENT);
    textf(360, 80, C_TEXT, "n=%u rotations=%u coverage=%.0f%%",
          (unsigned)m->count, (unsigned)m->full_rotations,
          m->total_sweep_rad * 57.2958f / 360.0f * 100.0f);
    textf(360, 98, C_DIM, "radius %.3f min %.3f max %.3f",
          m->mean_radius, m->min_radius, m->max_radius);
    textf(360, 114, C_DIM, "dev max %.3f mean %.3f rms %.3f",
          m->max_radial_deviation, m->mean_radial_deviation, m->rms_radial_deviation);
    textf(360, 130, C_DIM, "gaps %.2f rad disc=%u seg=%u",
          m->max_angular_gap_rad, (unsigned)m->discontinuity_count,
          (unsigned)m->segment_count);
    text(360, 154,
         g_gfx.circle_recording[port] ? "RECORDING" : tr(LOC_STR_RESULTS_NOT_TESTED),
         g_gfx.circle_recording[port] ? C_WARN : C_DIM);
    text(360, 176, "CROSS start/stop   SQUARE clear", C_DIM);
}

static void screen_vibration(const PS2TestAppState *state)
{
    uint8_t port = settings_port(&state->settings);
    PS2TestVibrationDisplay d;
    ps2test_vibration_get_display(port, &d);
    text(20, 60, tr(LOC_STR_VIBRATION_TITLE), C_ACCENT);
    textf(20, 84, d.available ? C_GOOD : C_WARN, "available=%u actuators=%u",
          (unsigned)d.available, (unsigned)d.actuator_count);
    {
        int i;
        for (i = 0; i < 6; ++i) {
            textf(20, 108 + i * 16, C_DIM, "act %d role %d cmd %u",
                  i, (int)d.roles[i], (unsigned)d.commanded[i]);
        }
    }
    text(360, 60, "CROSS pulse   TRIANGLE sustain", C_DIM);
    text(360, 78, "CIRCLE alternate   SQUARE stop", C_DIM);
}

static void screen_storage(const PS2TestAppState *state)
{
    const PS2TestStorageState *st = ps2test_storage_state();
    (void)state;
    if (st == NULL) {
        text(20, 60, tr(LOC_STR_STORAGE_ERROR), C_DIM);
        return;
    }
    if (st->view == PS2TEST_STORAGE_VIEW_CARDS) {
        uint8_t i;
        text(20, 52, tr(LOC_STR_STORAGE_MEMORY_CARD), C_ACCENT);
        for (i = 0; i < MC_SLOT_COUNT; ++i) {
            textf(20, 76 + i * 18, C_TEXT, "slot %d: %s free=%dKB",
                  (int)i + 1, mc_status_to_cstr(st->cards[i].status),
                  (int)st->cards[i].free_kb);
        }
        textf(20, 124, C_DIM, "path %s", st->mc_browser.current_path);
        if (st->mc_viewer_open) {
            fv_hex_line_t lines[FV_MAX_LINES];
            int32_t n = 0;
            int k;
            (void)file_viewer_read_lines((file_viewer_t *)&st->mc_viewer, lines, FV_MAX_LINES, &n);
            for (k = 0; k < n; ++k) {
                char line[80];
                file_viewer_format_line(&lines[k], line, sizeof(line));
                textf(20, 148 + k * 12, C_DIM, "%s", line);
            }
        } else {
            int32_t j;
            for (j = 0; j < st->mc_browser.entry_count && j < 18; ++j) {
                const mc_dir_entry_t *e = &st->mc_browser.entries[j];
                uint32_t col = (j == st->mc_browser.selected_index) ? C_ACCENT : C_DIM;
                textf(20, 148 + j * 12, col, "%c %-28s %u",
                      e->kind == MC_ENTRY_DIR ? 'D' : 'F', e->name,
                      (unsigned)e->size_bytes);
            }
        }
        text(360, 360, tr(LOC_STR_STORAGE_READONLY), C_DIM);
    } else {
        uint8_t i;
        text(20, 52, tr(LOC_STR_STORAGE_HDD), C_ACCENT);
        textf(20, 76, C_TEXT, "%s total=%uMB free=%uMB",
              ps2test_hdd_status_to_cstr(st->hdd.status),
              (unsigned)st->hdd.info.total_mb, (unsigned)st->hdd.info.free_mb);
        for (i = 0; i < st->hdd.partition_count && i < 12; ++i) {
            textf(20, 100 + i * 14, C_DIM, "%s %s %uMB %s",
                  st->hdd.partitions[i].name,
                  ps2test_hdd_fs_kind_to_cstr(st->hdd.partitions[i].kind),
                  (unsigned)st->hdd.partitions[i].size_mb,
                  st->hdd.partitions[i].supported ? "PFS" : tr(LOC_STR_STORAGE_UNSUPPORTED));
        }
        if (st->fs_browser.mounted) {
            int32_t j;
            textf(20, 290, C_ACCENT, "mount %s path %s", st->fs_browser.mountpoint, st->fs_browser.path);
            for (j = 0; j < st->fs_browser.count && j < 8; ++j) {
                const fs_dir_entry_t *e = &st->fs_browser.entries[j];
                textf(20, 310 + j * 12,
                      j == st->fs_browser.selected ? C_ACCENT : C_DIM,
                      "%c %-24s %u", e->kind == FS_ENTRY_DIR ? 'D' : 'F',
                      e->name, (unsigned)e->size_bytes);
            }
        }
        text(360, 360, tr(LOC_STR_STORAGE_READONLY), C_DIM);
    }
}

static void screen_settings(const PS2TestAppState *state)
{
    static const uint16_t ids[SETTINGS_ITEM_COUNT] = {
        LOC_STR_SETTINGS_LANGUAGE, LOC_STR_SETTINGS_TITLE_SAFE,
        LOC_STR_SETTINGS_RAW_VALUES, LOC_STR_SETTINGS_PORT,
        LOC_STR_SETTINGS_LANGUAGE, LOC_STR_SETTINGS_RAW_VALUES
    };
    int i;
    text(20, 56, tr(LOC_STR_SETTINGS_TITLE), C_ACCENT);
    for (i = 0; i < SETTINGS_ITEM_COUNT; ++i) {
        uint32_t col = (i == (int)state->settings_item) ? C_ACCENT : C_DIM;
        textf(20, 84 + i * 22, col, "%s", tr(ids[i]));
    }
    textf(20, 230, C_TEXT, "language=%s deadzone=%u%% calib=%s",
          settings_language_code(state->settings.language),
          (unsigned)settings_deadzone_percent(&state->settings),
          settings_calibration_enabled(&state->settings) ? "measured" : "nominal");
    text(20, 270, "UP/DOWN select  CROSS change  SQUARE language", C_DIM);
}

static void screen_help(void)
{
    text(20, 56, tr(LOC_STR_HELP_TITLE), C_ACCENT);
    text(20, 84, tr(LOC_STR_HELP_NAVIGATION), C_TEXT);
    text(20, 108, tr(LOC_STR_HELP_PORT_SWITCH), C_DIM);
    text(20, 130, tr(LOC_STR_HELP_EXIT), C_DIM);
    text(20, 154, tr(LOC_STR_HELP_TOGGLE_RAW), C_DIM);
    text(20, 176, tr(LOC_STR_HELP_NEXT_LANG), C_DIM);
}

void ps2test_graphics_init(PS2TestAppState *state)
{
    int i;
    memset(&g_gfx, 0, sizeof(g_gfx));
    g_gfx.prev_buttons = 0xFFFFFFFFu;
    for (i = 0; i < 2; ++i) {
        analog_viz_trail_init(&g_gfx.trail[i]);
        ps2t_circle_trajectory_init(&g_gfx.circle[i]);
        memset(&g_gfx.metrics[i], 0, sizeof(g_gfx.metrics[i]));
    }
    ps2test_vibration_init();
    if (renderer_init_default() == 0 && state != NULL) {
        app_mark_module(state, PS2TEST_MODULE_GRAPHICS);
        g_gfx.inited = 1;
    }
}

void ps2test_graphics_input(PS2TestAppState *state, uint32_t buttons)
{
    uint32_t pressed;
    uint8_t port;

    if (!g_gfx.inited || state == NULL) {
        g_gfx.prev_buttons = buttons;
        return;
    }
    pressed_bits(buttons, &pressed);
    port = settings_port(&state->settings);

    if (state->screen == PS2TEST_SCREEN_SETTINGS) {
        if (pressed & PAD_UP) {
            state->settings_item = (SettingsItem)((state->settings_item + SETTINGS_ITEM_COUNT - 1) % SETTINGS_ITEM_COUNT);
        } else if (pressed & PAD_DOWN) {
            state->settings_item = (SettingsItem)((state->settings_item + 1) % SETTINGS_ITEM_COUNT);
        } else if (pressed & PAD_CROSS) {
            settings_apply_action(&state->settings, state->settings_item);
            if (state->settings_item == SETTINGS_ITEM_LANGUAGE) {
                loc_set_language(loc_from_settings_language((int)state->settings.language));
            }
        } else if (pressed & PAD_SQUARE) {
            settings_apply_action(&state->settings, SETTINGS_ITEM_LANGUAGE);
            loc_set_language(loc_from_settings_language((int)state->settings.language));
        }
        return;
    }

    if (state->screen == PS2TEST_SCREEN_CIRCLE) {
        if (pressed & PAD_CROSS) {
            g_gfx.circle_recording[port] = (uint8_t)!g_gfx.circle_recording[port];
            if (!g_gfx.circle_recording[port]) {
                ps2t_circle_compute_metrics(&g_gfx.circle[port], 0.10f, 0.35f, 0.35f, 0.20f,
                                            &g_gfx.metrics[port]);
            }
        } else if (pressed & PAD_SQUARE) {
            ps2t_circle_trajectory_init(&g_gfx.circle[port]);
            memset(&g_gfx.metrics[port], 0, sizeof(g_gfx.metrics[port]));
            g_gfx.circle_recording[port] = 0;
        }
        return;
    }

    if (state->screen == PS2TEST_SCREEN_VIBRATION) {
        if (pressed & PAD_CROSS) {
            (void)ps2test_vibration_start_pulse(port, PS2TEST_VIB_ROLE_SMALL, 128, 20);
        } else if (pressed & PAD_TRIANGLE) {
            (void)ps2test_vibration_start_sustained(port, PS2TEST_VIB_ROLE_LARGE, 128);
        } else if (pressed & PAD_CIRCLE) {
            (void)ps2test_vibration_start_alternating(port, 128, 160, 24);
        } else if (pressed & PAD_SQUARE) {
            ps2test_vibration_stop_manual(port);
        }
    }
}

static void record_trails_and_circle(const PS2TestAppState *state, uint8_t port)
{
    ps2t_analog_sample_t lx, rx;
    analog_sample_for(state, port, &lx, &rx);

    if (state->pad_raw[port].lx != g_gfx.prev_lx[port] ||
        state->pad_raw[port].ly != g_gfx.prev_ly[port]) {
        analog_viz_trail_push(&g_gfx.trail[0], lx.nx, lx.ny);
    }
    if (state->pad_raw[port].rx != g_gfx.prev_rx[port] ||
        state->pad_raw[port].ry != g_gfx.prev_ry[port]) {
        analog_viz_trail_push(&g_gfx.trail[1], rx.nx, rx.ny);
    }
    g_gfx.prev_lx[port] = state->pad_raw[port].lx;
    g_gfx.prev_ly[port] = state->pad_raw[port].ly;
    g_gfx.prev_rx[port] = state->pad_raw[port].rx;
    g_gfx.prev_ry[port] = state->pad_raw[port].ry;

    if (g_gfx.circle_recording[port] && state->pad_connected[port]) {
        (void)ps2t_circle_trajectory_add(&g_gfx.circle[port], rx.nx, rx.ny, state->frame * 16u);
    }
}

void ps2test_graphics_render(const PS2TestAppState *state)
{
    uint8_t port;
    if (!g_gfx.inited || state == NULL) {
        return;
    }
    port = settings_port(&state->settings);
    record_trails_and_circle(state, port);
    if (state->screen != PS2TEST_SCREEN_VIBRATION) {
        ps2test_vibration_stop(port);
    } else {
        ps2test_vibration_tick(port, state->frame);
    }

    renderer_begin_frame();
    draw_header(state);
    switch (state->screen) {
        case PS2TEST_SCREEN_CONTROLLER: screen_controller(state); break;
        case PS2TEST_SCREEN_BUTTONS: screen_buttons(state); break;
        case PS2TEST_SCREEN_ANALOG: screen_analog(state); break;
        case PS2TEST_SCREEN_CIRCLE: screen_circle(state); break;
        case PS2TEST_SCREEN_VIBRATION: screen_vibration(state); break;
        case PS2TEST_SCREEN_STORAGE: screen_storage(state); break;
        case PS2TEST_SCREEN_SETTINGS: screen_settings(state); break;
        case PS2TEST_SCREEN_HELP: screen_help(); break;
        default: break;
    }
    draw_status_bar(state);
    renderer_end_frame();
}
