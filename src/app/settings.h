#ifndef PS2TEST_SETTINGS_H
#define PS2TEST_SETTINGS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    SETTINGS_LANG_EN = 0,
    SETTINGS_LANG_RU,
    SETTINGS_LANG_PT_BR,
    SETTINGS_LANG_COUNT
} SettingsLanguage;

typedef enum {
    SETTINGS_ITEM_LANGUAGE = 0,
    SETTINGS_ITEM_TITLE_SAFE,
    SETTINGS_ITEM_RAW_VALUES,
    SETTINGS_ITEM_PORT,
    SETTINGS_ITEM_CALIBRATION,
    SETTINGS_ITEM_DEADZONE,
    SETTINGS_ITEM_COUNT
} SettingsItem;

/* Analog calibration preference. OFF uses the nominal center (0x80);
 * MEASURED uses measured center offsets when the controller module provides
 * them. No offset value is fabricated when calibration is unavailable. */
typedef enum {
    SETTINGS_CALIB_NOMINAL = 0,
    SETTINGS_CALIB_MEASURED,
    SETTINGS_CALIB_COUNT
} SettingsCalibration;

typedef struct {
    SettingsLanguage   language;
    uint8_t            selected_port; /* 0 or 1 */
    uint8_t            show_raw_values;
    uint8_t            title_safe;
    SettingsCalibration calibration;
    uint8_t            deadzone_percent; /* 0..40, radial deadzone */
} Settings;

void            settings_init(Settings *settings);
void            settings_reset(Settings *settings);
void            settings_apply_action(Settings *settings, SettingsItem item);
void            settings_cycle_port(Settings *settings);
SettingsLanguage settings_next_language(SettingsLanguage language);
const char     *settings_language_code(SettingsLanguage language);
uint8_t         settings_port(const Settings *settings);
SettingsCalibration settings_next_calibration(SettingsCalibration calibration);
void            settings_cycle_calibration(Settings *settings);
void            settings_adjust_deadzone(Settings *settings, int delta);
uint8_t         settings_calibration_enabled(const Settings *settings);
uint8_t         settings_deadzone_percent(const Settings *settings);

#ifdef __cplusplus
}
#endif

#endif /* PS2TEST_SETTINGS_H */
