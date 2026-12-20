#ifndef PS2TEST_APP_H
#define PS2TEST_APP_H

#include <stdint.h>

#include "navigation.h"
#include "settings.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Module presence flags. A module sets its own bit during init through
 * app_mark_module(); the core never guesses a capability from a file format
 * or from a reading. */
#define PS2TEST_MODULE_CONTROLLER   (0x01u)
#define PS2TEST_MODULE_GRAPHICS     (0x02u)
#define PS2TEST_MODULE_LOCALIZATION (0x04u)
#define PS2TEST_MODULE_STORAGE      (0x08u)
#define PS2TEST_MODULE_VIBRATION    (0x10u)

/* Eight screens. CONTROLLER stays 0: the ELF boots into the live view. */
typedef enum {
    PS2TEST_SCREEN_CONTROLLER = 0,
    PS2TEST_SCREEN_BUTTONS,
    PS2TEST_SCREEN_ANALOG,
    PS2TEST_SCREEN_CIRCLE,
    PS2TEST_SCREEN_VIBRATION,
    PS2TEST_SCREEN_STORAGE,
    PS2TEST_SCREEN_SETTINGS,
    PS2TEST_SCREEN_HELP,
    PS2TEST_SCREEN_COUNT
} PS2TestScreen;

/* Raw pad boundary values. Core preserves these bytes and never substitutes
 * synthetic measurements for missing hardware data. */
typedef struct {
    uint32_t buttons;
    uint8_t  lx;
    uint8_t  ly;
    uint8_t  rx;
    uint8_t  ry;
} PS2TestPadRaw;

typedef struct {
    PS2TestScreen   screen;
    Settings        settings;
    NavigationState nav;
    PS2TestPadRaw   pad_raw[2];
    uint8_t         pad_connected[2];
    uint8_t         module_mask;
    uint8_t         pad_init_ok;
    uint8_t         running;
    uint32_t        frame;
    SettingsItem    settings_item; /* highlighted item on the settings screen */
} PS2TestAppState;

void app_init(PS2TestAppState *state);
int  app_run(PS2TestAppState *state);
void app_shutdown(PS2TestAppState *state);
void app_mark_module(PS2TestAppState *state, uint8_t module_bit);
void app_set_pad_status(PS2TestAppState *state, uint8_t pad_init_ok);
void app_set_screen(PS2TestAppState *state, PS2TestScreen screen);
PS2TestScreen app_shift_screen(PS2TestScreen screen, int delta);

/* String IDs owned by core. Localization maps these IDs; core does not embed
 * translated literals in the loop or renderer. */
typedef enum {
    PS2TEST_STR_APP_TITLE = 0x0100,
    PS2TEST_STR_APP_PORT,
    PS2TEST_STR_APP_CONNECTED,
    PS2TEST_STR_APP_DISCONNECTED,
    PS2TEST_STR_APP_UNAVAILABLE,
    PS2TEST_STR_APP_EXIT_HINT
} PS2TestAppStringId;

/* -------------------------------------------------------------------------
 * Integration hooks.
 *
 * Weak no-op fallbacks are defined in app.c so this baseline links without
 * the other modules. A strong definition in another module replaces the
 * fallback at link time. Fallbacks report "unavailable" and never fabricate
 * readings. These signatures are the published core contract; integration
 * mismatches are coordinated through docs/interface-contract.md.
 * ------------------------------------------------------------------------- */
void        ps2test_controller_init(PS2TestAppState *state);
void        ps2test_controller_poll(uint8_t port, PS2TestPadRaw *raw, uint8_t *connected);
void        ps2test_controller_feed(uint8_t port, const PS2TestPadRaw *raw, uint8_t connected);
void        ps2test_vibration_stop(uint8_t port);
void        ps2test_graphics_init(PS2TestAppState *state);
void        ps2test_graphics_input(PS2TestAppState *state, uint32_t buttons);
void        ps2test_graphics_render(const PS2TestAppState *state);
void        ps2test_storage_init(PS2TestAppState *state);
void        ps2test_storage_input(PS2TestAppState *state, uint32_t buttons);
void        ps2test_storage_shutdown(PS2TestAppState *state);
const char *ps2test_localize(uint16_t string_id);

#ifdef __cplusplus
}
#endif

#endif /* PS2TEST_APP_H */
