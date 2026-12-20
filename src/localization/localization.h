#ifndef PS2TEST_LOCALIZATION_H
#define PS2TEST_LOCALIZATION_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Centralized localization API.
 *
 * String IDs are stable across builds/releases. Core and modules must reference
 * these IDs (or the mirrored core IDs in src/app/app.h) rather than embedding
 * translated literals.
 *
 * Notes on character encoding:
 * - Strings should be ASCII-compatible where possible.
 * - Russian (ru) and Portuguese (pt-BR) translations may include UTF-8 encoded
 *   non-ASCII characters (Cyrillic, accented Latin). If UTF-8 is used, the
 *   active renderer/font pipeline must provide glyphs for those codepoints
 *   (or an explicit fallback). Otherwise characters may not display correctly
 *   on real PS2 hardware.
 */

typedef enum {
    LOC_LANG_EN = 0,
    LOC_LANG_RU,
    LOC_LANG_PT_BR,
    LOC_LANG_COUNT
} LocLanguage;

/* Stable string IDs. Values 0x0100..0x0105 mirror PS2TestAppStringId in
 * src/app/app.h for the core boot/controller screen strings. */
typedef enum {
    /* Core/app (mirror of PS2TestAppStringId) */
    LOC_STR_APP_TITLE = 0x0100,
    LOC_STR_APP_PORT = 0x0101,
    LOC_STR_APP_CONNECTED = 0x0102,
    LOC_STR_APP_DISCONNECTED = 0x0103,
    LOC_STR_APP_UNAVAILABLE = 0x0104,
    LOC_STR_APP_EXIT_HINT = 0x0105,

    /* Help/navigation */
    LOC_STR_HELP_TITLE = 0x0200,
    LOC_STR_HELP_NAVIGATION = 0x0201,
    LOC_STR_HELP_EXIT = 0x0202,
    LOC_STR_HELP_PORT_SWITCH = 0x0203,
    LOC_STR_HELP_TOGGLE_RAW = 0x0204,
    LOC_STR_HELP_NEXT_LANG = 0x0205,
    LOC_STR_HELP_TOGGLE_TITLE_SAFE = 0x0206,

    /* Settings/menu labels */
    LOC_STR_SETTINGS_TITLE = 0x0300,
    LOC_STR_SETTINGS_LANGUAGE = 0x0301,
    LOC_STR_SETTINGS_TITLE_SAFE = 0x0302,
    LOC_STR_SETTINGS_RAW_VALUES = 0x0303,
    LOC_STR_SETTINGS_PORT = 0x0304,
    LOC_STR_SETTINGS_ON = 0x0305,
    LOC_STR_SETTINGS_OFF = 0x0306,
    LOC_STR_MENU_TITLE = 0x0307,
    LOC_STR_MENU_CONTROLLER = 0x0308,
    LOC_STR_MENU_STORAGE = 0x0309,
    LOC_STR_MENU_SETTINGS = 0x030A,
    LOC_STR_MENU_EXIT = 0x030B,
    LOC_STR_SETTINGS_CALIBRATION = 0x030C,
    LOC_STR_SETTINGS_DEADZONE = 0x030D,

    /* Controller/states */
    LOC_STR_CONTROLLER_TITLE = 0x0400,
    LOC_STR_CONTROLLER_PORT = 0x0401,
    LOC_STR_CONTROLLER_STATE = 0x0402,
    LOC_STR_CONTROLLER_BUTTONS = 0x0403,
    LOC_STR_CONTROLLER_ANALOG_LEFT = 0x0404,
    LOC_STR_CONTROLLER_ANALOG_RIGHT = 0x0405,
    LOC_STR_CONTROLLER_RAW = 0x0406,
    LOC_STR_CONTROLLER_NORMALIZED = 0x0407,
    LOC_STR_CONTROLLER_NO_DATA = 0x0408,
    LOC_STR_CONTROLLER_UNAVAILABLE = 0x0409,
    LOC_STR_STATE_OK = 0x040A,
    LOC_STR_STATE_WARN = 0x040B,
    LOC_STR_STATE_ERROR = 0x040C,
    LOC_STR_STATE_UNKNOWN = 0x040D,

    /* Storage */
    LOC_STR_STORAGE_TITLE = 0x0500,
    LOC_STR_STORAGE_MEMORY_CARD = 0x0501,
    LOC_STR_STORAGE_HDD = 0x0502,
    LOC_STR_STORAGE_NOT_PRESENT = 0x0503,
    LOC_STR_STORAGE_PRESENT = 0x0504,
    LOC_STR_STORAGE_UNSUPPORTED = 0x0505,
    LOC_STR_STORAGE_READONLY = 0x0506,
    LOC_STR_STORAGE_NO_MEDIA = 0x0507,
    LOC_STR_STORAGE_ERROR = 0x0508,

    /* Vibration */
    LOC_STR_VIBRATION_TITLE = 0x0600,
    LOC_STR_VIBRATION_SMALL = 0x0601,
    LOC_STR_VIBRATION_LARGE = 0x0602,
    LOC_STR_VIBRATION_STOP = 0x0603,
    LOC_STR_VIBRATION_UNAVAILABLE = 0x0604,

    /* Graphics/UI */
    LOC_STR_UI_TITLE_SAFE_ON = 0x0700,
    LOC_STR_UI_TITLE_SAFE_OFF = 0x0701,
    LOC_STR_UI_PRESS_START = 0x0702,
    LOC_STR_UI_LOADING = 0x0703,

    /* Results/diagnostics */
    LOC_STR_RESULTS_TITLE = 0x0800,
    LOC_STR_RESULTS_SUMMARY = 0x0801,
    LOC_STR_RESULTS_PASS = 0x0802,
    LOC_STR_RESULTS_FAIL = 0x0803,
    LOC_STR_RESULTS_NOT_TESTED = 0x0804,
    LOC_STR_RESULTS_DRIFT = 0x0805,
    LOC_STR_RESULTS_CIRCLE = 0x0806,

    /* Errors (generic) */
    LOC_STR_ERR_GENERIC = 0x0900,
    LOC_STR_ERR_NOT_INITIALIZED = 0x0901,
    LOC_STR_ERR_HARDWARE_UNAVAILABLE = 0x0902,
    LOC_STR_ERR_READ_FAILED = 0x0903,
    LOC_STR_ERR_UNSUPPORTED_FORMAT = 0x0904,

    LOC_STR_COUNT_SENTINEL /* not a real string; for bounds checks if needed */
} LocStringId;

/* API */
void        loc_set_language(LocLanguage lang);
LocLanguage loc_get_language(void);
const char *loc_get(uint16_t id);

/* Language list API */
int         loc_language_count(void);
const char *loc_language_name(int idx); /* human readable name */
const char *loc_language_id(int idx);   /* e.g. "en", "ru", "pt-BR" */

/* Compatibility helper used by app integration: map SettingsLanguage->LocLanguage */
LocLanguage loc_from_settings_language(int settings_lang);

/* Strong definition of the core hook declared in src/app/app.h. Signature is
 * identical; app.c provides a weak fallback that this definition replaces at
 * link time. Declared here so localization consumers/tests need not include
 * the core app header. */
const char *ps2test_localize(uint16_t string_id);

#ifdef __cplusplus
}
#endif

#endif /* PS2TEST_LOCALIZATION_H */
