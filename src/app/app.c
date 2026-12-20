#include <stddef.h>
#include <string.h>

#include "app.h"
#include "localization.h"

#ifndef _MSC_VER
#define PS2TEST_WEAK __attribute__((weak))
#else
#define PS2TEST_WEAK
#endif

/* Keep the localization table in sync with the language preference. */
static void sync_localization(PS2TestAppState *state)
{
    if (state == NULL) {
        return;
    }

    loc_set_language(loc_from_settings_language((int)state->settings.language));
}

/* --- Weak fallbacks -----------------------------------------------------
 * Deliberately inert: they leave readings zeroed and connected == 0 so the
 * UI can label the capability unavailable instead of showing fake data.
 */
PS2TEST_WEAK
void ps2test_controller_init(PS2TestAppState *state)
{
    (void)state;
}

PS2TEST_WEAK
void ps2test_controller_poll(uint8_t port, PS2TestPadRaw *raw, uint8_t *connected)
{
    (void)port;

    if (raw != NULL) {
        memset(raw, 0, sizeof(*raw));
    }
    if (connected != NULL) {
        *connected = 0u;
    }
}

PS2TEST_WEAK
void ps2test_controller_feed(uint8_t port, const PS2TestPadRaw *raw, uint8_t connected)
{
    (void)port;
    (void)raw;
    (void)connected;
}

PS2TEST_WEAK
void ps2test_vibration_stop(uint8_t port)
{
    (void)port;
}

PS2TEST_WEAK
void ps2test_graphics_init(PS2TestAppState *state)
{
    (void)state;
}

PS2TEST_WEAK
void ps2test_graphics_input(PS2TestAppState *state, uint32_t buttons)
{
    (void)state;
    (void)buttons;
}

PS2TEST_WEAK
void ps2test_graphics_render(const PS2TestAppState *state)
{
    (void)state;
}

PS2TEST_WEAK
void ps2test_storage_init(PS2TestAppState *state)
{
    (void)state;
}

PS2TEST_WEAK
void ps2test_storage_input(PS2TestAppState *state, uint32_t buttons)
{
    (void)state;
    (void)buttons;
}

PS2TEST_WEAK
void ps2test_storage_shutdown(PS2TestAppState *state)
{
    (void)state;
}

PS2TEST_WEAK
const char *ps2test_localize(uint16_t string_id)
{
    (void)string_id;
    return "";
}

/* --- Application lifecycle --------------------------------------------- */

void app_init(PS2TestAppState *state)
{
    if (state == NULL) {
        return;
    }

    memset(state, 0, sizeof(*state));
    settings_init(&state->settings);
    sync_localization(state);
    navigation_init(&state->nav);
    app_set_screen(state, PS2TEST_SCREEN_CONTROLLER);
    state->running = 1u;

    ps2test_controller_init(state);
    ps2test_graphics_init(state);
    ps2test_storage_init(state);
}

void app_mark_module(PS2TestAppState *state, uint8_t module_bit)
{
    if (state != NULL) {
        state->module_mask = (uint8_t)(state->module_mask | module_bit);
    }
}

void app_set_screen(PS2TestAppState *state, PS2TestScreen screen)
{
    if (state != NULL && (int)screen >= 0 && screen < PS2TEST_SCREEN_COUNT) {
        state->screen = screen;
        state->settings_item = (SettingsItem)0;
    }
}

PS2TestScreen app_shift_screen(PS2TestScreen screen, int delta)
{
    int value;

    if ((int)screen < 0 || screen >= PS2TEST_SCREEN_COUNT) {
        return PS2TEST_SCREEN_CONTROLLER;
    }

    value = (int)screen + delta;
    value %= (int)PS2TEST_SCREEN_COUNT;
    if (value < 0) {
        value += (int)PS2TEST_SCREEN_COUNT;
    }

    return (PS2TestScreen)value;
}

void app_set_pad_status(PS2TestAppState *state, uint8_t pad_init_ok)
{
    if (state == NULL) {
        return;
    }

    state->pad_init_ok = (uint8_t)(pad_init_ok ? 1u : 0u);
    if (!state->pad_init_ok) {
        state->pad_connected[0] = 0u;
        state->pad_connected[1] = 0u;
    }
}

int app_run(PS2TestAppState *state)
{
    uint8_t port;

    if (state == NULL) {
        return -1;
    }

    while (state->running) {
        for (port = 0u; port < 2u; ++port) {
            PS2TestPadRaw raw;
            uint8_t connected = 0u;
            uint8_t was_connected = state->pad_connected[port];

            memset(&raw, 0, sizeof(raw));
            ps2test_controller_poll(port, &raw, &connected);

            if (!connected && was_connected) {
                /* Disconnect: stop vibration before reporting the change. */
                ps2test_vibration_stop(port);
            }

            state->pad_raw[port] = raw;
            state->pad_connected[port] = connected;

            if (connected || was_connected) {
                ps2test_controller_feed(port, &raw, connected);
            }
        }

        {
            uint8_t active_port = settings_port(&state->settings);
            uint32_t active_buttons = state->pad_connected[active_port]
                ? state->pad_raw[active_port].buttons : 0u;
            switch (navigation_update(&state->nav, active_buttons)) {
        case NAV_ACTION_EXIT:
            state->running = 0u;
            break;
        case NAV_ACTION_SCREEN_PREV:
            app_set_screen(state, app_shift_screen(state->screen, -1));
            break;
        case NAV_ACTION_SCREEN_NEXT:
            app_set_screen(state, app_shift_screen(state->screen, 1));
            break;
        case NAV_ACTION_PORT_PREV:
        case NAV_ACTION_PORT_NEXT:
            /* Two opened ports: cycling reaches the other port either way. */
            settings_cycle_port(&state->settings);
            break;
        case NAV_ACTION_SETTINGS_PREV:
            state->settings_item = (SettingsItem)
                ((state->settings_item + SETTINGS_ITEM_COUNT - 1u) % SETTINGS_ITEM_COUNT);
            break;
        case NAV_ACTION_SETTINGS_NEXT:
            state->settings_item = (SettingsItem)
                ((state->settings_item + 1u) % SETTINGS_ITEM_COUNT);
            break;
        case NAV_ACTION_SETTINGS_APPLY:
            settings_apply_action(&state->settings, state->settings_item);
            if (state->settings_item == SETTINGS_ITEM_LANGUAGE) {
                sync_localization(state);
            }
            break;
        case NAV_ACTION_TOGGLE_RAW:
            settings_apply_action(&state->settings, SETTINGS_ITEM_RAW_VALUES);
            break;
        case NAV_ACTION_NEXT_LANGUAGE:
            settings_apply_action(&state->settings, SETTINGS_ITEM_LANGUAGE);
            sync_localization(state);
            break;
        case NAV_ACTION_TOGGLE_TITLE_SAFE:
            settings_apply_action(&state->settings, SETTINGS_ITEM_TITLE_SAFE);
            break;
            default:
                break;
            }
        }

        {
            uint8_t active_port = settings_port(&state->settings);
            uint32_t active_buttons = state->pad_connected[active_port]
                ? state->pad_raw[active_port].buttons : 0u;
            if (state->screen == PS2TEST_SCREEN_STORAGE) {
                ps2test_storage_input(state, active_buttons);
            } else {
                ps2test_graphics_input(state, active_buttons);
            }
        }

        ps2test_graphics_render(state);
        ++state->frame;
    }

    return 0;
}

void app_shutdown(PS2TestAppState *state)
{
    uint8_t port;

    if (state == NULL) {
        return;
    }

    for (port = 0u; port < 2u; ++port) {
        ps2test_vibration_stop(port);
    }
    ps2test_storage_shutdown(state);
    state->running = 0u;
}
