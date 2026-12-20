#include "localization.h"

const char *const LOC_TABLE_EN[(int)LOC_STR_COUNT_SENTINEL] = {
    /* Core/app */
    [LOC_STR_APP_TITLE] = "PS2TEST",
    [LOC_STR_APP_PORT] = "Port",
    [LOC_STR_APP_CONNECTED] = "Connected",
    [LOC_STR_APP_DISCONNECTED] = "Disconnected",
    [LOC_STR_APP_UNAVAILABLE] = "Unavailable",
    [LOC_STR_APP_EXIT_HINT] = "SELECT+START: Exit",

    /* Help/navigation */
    [LOC_STR_HELP_TITLE] = "Help / Controls",
    [LOC_STR_HELP_NAVIGATION] = "Use pad to navigate and test",
    [LOC_STR_HELP_EXIT] = "SELECT+START: Exit app",
    [LOC_STR_HELP_PORT_SWITCH] = "L1/R1: Screen  LEFT/RIGHT: Port",
    [LOC_STR_HELP_TOGGLE_RAW] = "Settings: Toggle raw values",
    [LOC_STR_HELP_NEXT_LANG] = "Settings: SQUARE next language",
    [LOC_STR_HELP_TOGGLE_TITLE_SAFE] = "Settings: Toggle title-safe area",

    /* Settings/menu */
    [LOC_STR_SETTINGS_TITLE] = "Settings",
    [LOC_STR_SETTINGS_LANGUAGE] = "Language",
    [LOC_STR_SETTINGS_TITLE_SAFE] = "Title-safe area",
    [LOC_STR_SETTINGS_RAW_VALUES] = "Raw values",
    [LOC_STR_SETTINGS_PORT] = "Port",
    [LOC_STR_SETTINGS_ON] = "On",
    [LOC_STR_SETTINGS_OFF] = "Off",
    [LOC_STR_MENU_TITLE] = "Main menu",
    [LOC_STR_MENU_CONTROLLER] = "Controller",
    [LOC_STR_MENU_STORAGE] = "Storage",
    [LOC_STR_MENU_SETTINGS] = "Settings",
    [LOC_STR_MENU_EXIT] = "Exit",
    [LOC_STR_SETTINGS_CALIBRATION] = "Calibration",
    [LOC_STR_SETTINGS_DEADZONE] = "Deadzone",

    /* Controller/states */
    [LOC_STR_CONTROLLER_TITLE] = "Controller diagnostics",
    [LOC_STR_CONTROLLER_PORT] = "Port",
    [LOC_STR_CONTROLLER_STATE] = "State",
    [LOC_STR_CONTROLLER_BUTTONS] = "Buttons",
    [LOC_STR_CONTROLLER_ANALOG_LEFT] = "Left stick",
    [LOC_STR_CONTROLLER_ANALOG_RIGHT] = "Right stick",
    [LOC_STR_CONTROLLER_RAW] = "Raw",
    [LOC_STR_CONTROLLER_NORMALIZED] = "Normalized",
    [LOC_STR_CONTROLLER_NO_DATA] = "No data",
    [LOC_STR_CONTROLLER_UNAVAILABLE] = "Controller unavailable",
    [LOC_STR_STATE_OK] = "OK",
    [LOC_STR_STATE_WARN] = "Warning",
    [LOC_STR_STATE_ERROR] = "Error",
    [LOC_STR_STATE_UNKNOWN] = "Unknown",

    /* Storage */
    [LOC_STR_STORAGE_TITLE] = "Storage",
    [LOC_STR_STORAGE_MEMORY_CARD] = "Memory card",
    [LOC_STR_STORAGE_HDD] = "HDD",
    [LOC_STR_STORAGE_NOT_PRESENT] = "Not present",
    [LOC_STR_STORAGE_PRESENT] = "Present",
    [LOC_STR_STORAGE_UNSUPPORTED] = "Unsupported",
    [LOC_STR_STORAGE_READONLY] = "Read-only",
    [LOC_STR_STORAGE_NO_MEDIA] = "No media",
    [LOC_STR_STORAGE_ERROR] = "Storage error",

    /* Vibration */
    [LOC_STR_VIBRATION_TITLE] = "Vibration",
    [LOC_STR_VIBRATION_SMALL] = "Small motor",
    [LOC_STR_VIBRATION_LARGE] = "Large motor",
    [LOC_STR_VIBRATION_STOP] = "Stop",
    [LOC_STR_VIBRATION_UNAVAILABLE] = "Vibration unavailable",

    /* Graphics/UI */
    [LOC_STR_UI_TITLE_SAFE_ON] = "Title-safe: ON",
    [LOC_STR_UI_TITLE_SAFE_OFF] = "Title-safe: OFF",
    [LOC_STR_UI_PRESS_START] = "Press START",
    [LOC_STR_UI_LOADING] = "Loading...",

    /* Results */
    [LOC_STR_RESULTS_TITLE] = "Results",
    [LOC_STR_RESULTS_SUMMARY] = "Summary",
    [LOC_STR_RESULTS_PASS] = "Pass",
    [LOC_STR_RESULTS_FAIL] = "Fail",
    [LOC_STR_RESULTS_NOT_TESTED] = "Not tested",
    [LOC_STR_RESULTS_DRIFT] = "Drift observed (input behavior)",
    [LOC_STR_RESULTS_CIRCLE] = "Circle accuracy",

    /* Errors */
    [LOC_STR_ERR_GENERIC] = "Error",
    [LOC_STR_ERR_NOT_INITIALIZED] = "Not initialized",
    [LOC_STR_ERR_HARDWARE_UNAVAILABLE] = "Hardware unavailable",
    [LOC_STR_ERR_READ_FAILED] = "Read failed",
    [LOC_STR_ERR_UNSUPPORTED_FORMAT] = "Unsupported format"
};
