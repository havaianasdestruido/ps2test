#include <stdio.h>
#include <string.h>

#include "localization/localization.h"

static int failures = 0;

#define CHECK(cond, msg) do { \
    if (!(cond)) { \
        fprintf(stderr, "FAIL: %s (line %d)\n", msg, __LINE__); \
        failures++; \
    } \
} while (0)

static const uint16_t ALL_IDS[] = {
    /* Core/app */
    LOC_STR_APP_TITLE,
    LOC_STR_APP_PORT,
    LOC_STR_APP_CONNECTED,
    LOC_STR_APP_DISCONNECTED,
    LOC_STR_APP_UNAVAILABLE,
    LOC_STR_APP_EXIT_HINT,

    /* Help/navigation */
    LOC_STR_HELP_TITLE,
    LOC_STR_HELP_NAVIGATION,
    LOC_STR_HELP_EXIT,
    LOC_STR_HELP_PORT_SWITCH,
    LOC_STR_HELP_TOGGLE_RAW,
    LOC_STR_HELP_NEXT_LANG,
    LOC_STR_HELP_TOGGLE_TITLE_SAFE,

    /* Settings/menu */
    LOC_STR_SETTINGS_TITLE,
    LOC_STR_SETTINGS_LANGUAGE,
    LOC_STR_SETTINGS_TITLE_SAFE,
    LOC_STR_SETTINGS_RAW_VALUES,
    LOC_STR_SETTINGS_PORT,
    LOC_STR_SETTINGS_ON,
    LOC_STR_SETTINGS_OFF,
    LOC_STR_MENU_TITLE,
    LOC_STR_MENU_CONTROLLER,
    LOC_STR_MENU_STORAGE,
    LOC_STR_MENU_SETTINGS,
    LOC_STR_MENU_EXIT,

    /* Controller/states */
    LOC_STR_CONTROLLER_TITLE,
    LOC_STR_CONTROLLER_PORT,
    LOC_STR_CONTROLLER_STATE,
    LOC_STR_CONTROLLER_BUTTONS,
    LOC_STR_CONTROLLER_ANALOG_LEFT,
    LOC_STR_CONTROLLER_ANALOG_RIGHT,
    LOC_STR_CONTROLLER_RAW,
    LOC_STR_CONTROLLER_NORMALIZED,
    LOC_STR_CONTROLLER_NO_DATA,
    LOC_STR_CONTROLLER_UNAVAILABLE,
    LOC_STR_STATE_OK,
    LOC_STR_STATE_WARN,
    LOC_STR_STATE_ERROR,
    LOC_STR_STATE_UNKNOWN,

    /* Storage */
    LOC_STR_STORAGE_TITLE,
    LOC_STR_STORAGE_MEMORY_CARD,
    LOC_STR_STORAGE_HDD,
    LOC_STR_STORAGE_NOT_PRESENT,
    LOC_STR_STORAGE_PRESENT,
    LOC_STR_STORAGE_UNSUPPORTED,
    LOC_STR_STORAGE_READONLY,
    LOC_STR_STORAGE_NO_MEDIA,
    LOC_STR_STORAGE_ERROR,

    /* Vibration */
    LOC_STR_VIBRATION_TITLE,
    LOC_STR_VIBRATION_SMALL,
    LOC_STR_VIBRATION_LARGE,
    LOC_STR_VIBRATION_STOP,
    LOC_STR_VIBRATION_UNAVAILABLE,

    /* Graphics/UI */
    LOC_STR_UI_TITLE_SAFE_ON,
    LOC_STR_UI_TITLE_SAFE_OFF,
    LOC_STR_UI_PRESS_START,
    LOC_STR_UI_LOADING,

    /* Results */
    LOC_STR_RESULTS_TITLE,
    LOC_STR_RESULTS_SUMMARY,
    LOC_STR_RESULTS_PASS,
    LOC_STR_RESULTS_FAIL,
    LOC_STR_RESULTS_NOT_TESTED,
    LOC_STR_RESULTS_DRIFT,
    LOC_STR_RESULTS_CIRCLE,

    /* Errors */
    LOC_STR_ERR_GENERIC,
    LOC_STR_ERR_NOT_INITIALIZED,
    LOC_STR_ERR_HARDWARE_UNAVAILABLE,
    LOC_STR_ERR_READ_FAILED,
    LOC_STR_ERR_UNSUPPORTED_FORMAT
};

static void test_language_list(void)
{
    CHECK(loc_language_count() == 3, "language count is 3");
    CHECK(strcmp(loc_language_id(0), "en") == 0, "lang 0 id en");
    CHECK(strcmp(loc_language_id(1), "ru") == 0, "lang 1 id ru");
    CHECK(strcmp(loc_language_id(2), "pt-BR") == 0, "lang 2 id pt-BR");
    CHECK(strcmp(loc_language_name(0), "English") == 0, "lang 0 name English");
    CHECK(strlen(loc_language_name(1)) > 0, "lang 1 name non-empty");
    CHECK(strlen(loc_language_name(2)) > 0, "lang 2 name non-empty");
    CHECK(strcmp(loc_language_id(-1), "") == 0, "invalid lang id returns empty");
    CHECK(strcmp(loc_language_name(99), "") == 0, "invalid lang name returns empty");
}

static void test_set_language_bounds(void)
{
    loc_set_language(LOC_LANG_RU);
    CHECK(loc_get_language() == LOC_LANG_RU, "set language RU");
    loc_set_language((LocLanguage)99);
    CHECK(loc_get_language() == LOC_LANG_EN, "invalid language falls back to EN");
    loc_set_language(LOC_LANG_EN);
}

static void test_all_ids_exist_for_lang(LocLanguage lang, const char *lang_name)
{
    size_t i;
    loc_set_language(lang);
    for (i = 0; i < sizeof(ALL_IDS) / sizeof(ALL_IDS[0]); ++i) {
        uint16_t id = ALL_IDS[i];
        const char *s = loc_get(id);
        if (s == NULL || s[0] == '\0') {
            fprintf(stderr, "FAIL: missing/empty string id=0x%04X lang=%s (index %u)\n",
                    (unsigned)id, lang_name, (unsigned)i);
            failures++;
        }
    }
}

static void test_all_ids_exist_all_languages(void)
{
    test_all_ids_exist_for_lang(LOC_LANG_EN, "en");
    test_all_ids_exist_for_lang(LOC_LANG_RU, "ru");
    test_all_ids_exist_for_lang(LOC_LANG_PT_BR, "pt-BR");
}

static void test_core_mirror_values(void)
{
    /* Must match PS2TestAppStringId values from src/app/app.h */
    CHECK(LOC_STR_APP_TITLE == 0x0100, "core id TITLE");
    CHECK(LOC_STR_APP_PORT == 0x0101, "core id PORT");
    CHECK(LOC_STR_APP_CONNECTED == 0x0102, "core id CONNECTED");
    CHECK(LOC_STR_APP_DISCONNECTED == 0x0103, "core id DISCONNECTED");
    CHECK(LOC_STR_APP_UNAVAILABLE == 0x0104, "core id UNAVAILABLE");
    CHECK(LOC_STR_APP_EXIT_HINT == 0x0105, "core id EXIT_HINT");
}

static void test_ps2test_localize_hook(void)
{
    const char *a;
    const char *b;
    loc_set_language(LOC_LANG_EN);
    a = loc_get(LOC_STR_APP_TITLE);
    b = ps2test_localize(LOC_STR_APP_TITLE);
    CHECK(strcmp(a, b) == 0, "ps2test_localize matches loc_get");

    loc_set_language(LOC_LANG_PT_BR);
    a = loc_get(LOC_STR_APP_DISCONNECTED);
    b = ps2test_localize(LOC_STR_APP_DISCONNECTED);
    CHECK(strcmp(a, b) == 0, "ps2test_localize matches loc_get (pt-BR)");
}

static void test_missing_id_returns_empty(void)
{
    loc_set_language(LOC_LANG_EN);
    CHECK(strcmp(loc_get(0xFFFF), "") == 0, "unknown id returns empty string");
    CHECK(strcmp(loc_get(0x0000), "") == 0, "zero id returns empty string");
}

static void test_from_settings_language(void)
{
    CHECK(loc_from_settings_language(0) == LOC_LANG_EN, "settings 0 -> EN");
    CHECK(loc_from_settings_language(1) == LOC_LANG_RU, "settings 1 -> RU");
    CHECK(loc_from_settings_language(2) == LOC_LANG_PT_BR, "settings 2 -> PT_BR");
    CHECK(loc_from_settings_language(99) == LOC_LANG_EN, "settings unknown -> EN");
}

static void test_translations_differ_where_expected(void)
{
    const char *en;
    const char *ru;
    const char *pt;
    loc_set_language(LOC_LANG_EN);
    en = loc_get(LOC_STR_APP_CONNECTED);
    loc_set_language(LOC_LANG_RU);
    ru = loc_get(LOC_STR_APP_CONNECTED);
    loc_set_language(LOC_LANG_PT_BR);
    pt = loc_get(LOC_STR_APP_CONNECTED);
    CHECK(strcmp(en, "Connected") == 0, "EN connected literal");
    CHECK(strcmp(ru, en) != 0, "RU connected differs from EN");
    CHECK(strcmp(pt, en) != 0, "PT connected differs from EN");
}

int main(void)
{
    test_language_list();
    test_core_mirror_values();
    test_set_language_bounds();
    test_all_ids_exist_all_languages();
    test_ps2test_localize_hook();
    test_missing_id_returns_empty();
    test_from_settings_language();
    test_translations_differ_where_expected();

    if (failures != 0) {
        fprintf(stderr, "%d localization test(s) failed\n", failures);
        return 1;
    }

    printf("localization tests: OK (%u ids x 3 languages)\n",
           (unsigned)(sizeof(ALL_IDS) / sizeof(ALL_IDS[0])));
    return 0;
}
