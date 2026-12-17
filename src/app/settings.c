#include <stddef.h>

#include "settings.h"

void settings_init(Settings *settings)
{
    if (settings == NULL) {
        return;
    }

    settings->language = SETTINGS_LANG_EN;
    settings->selected_port = 0u;
    settings->show_raw_values = 0u;
    settings->title_safe = 1u;
}

void settings_reset(Settings *settings)
{
    settings_init(settings);
}

void settings_cycle_port(Settings *settings)
{
    if (settings == NULL) {
        return;
    }

    /* Only ports 0 and 1 are opened by main.c. */
    settings->selected_port = (uint8_t)((settings->selected_port + 1u) & 1u);
}

SettingsLanguage settings_next_language(SettingsLanguage language)
{
    if (language >= SETTINGS_LANG_COUNT) {
        return SETTINGS_LANG_EN;
    }

    return (SettingsLanguage)(((int)language + 1) % (int)SETTINGS_LANG_COUNT);
}

const char *settings_language_code(SettingsLanguage language)
{
    switch (language) {
    case SETTINGS_LANG_EN:
        return "en";
    case SETTINGS_LANG_RU:
        return "ru";
    case SETTINGS_LANG_PT_BR:
        return "pt-BR";
    default:
        return "en";
    }
}

void settings_apply_action(Settings *settings, SettingsItem item)
{
    if (settings == NULL) {
        return;
    }

    switch (item) {
    case SETTINGS_ITEM_LANGUAGE:
        settings->language = settings_next_language(settings->language);
        break;
    case SETTINGS_ITEM_TITLE_SAFE:
        settings->title_safe = (uint8_t)(settings->title_safe ? 0u : 1u);
        break;
    case SETTINGS_ITEM_RAW_VALUES:
        settings->show_raw_values = (uint8_t)(settings->show_raw_values ? 0u : 1u);
        break;
    case SETTINGS_ITEM_PORT:
        settings_cycle_port(settings);
        break;
    default:
        break;
    }
}

uint8_t settings_port(const Settings *settings)
{
    if (settings == NULL) {
        return 0u;
    }

    return (uint8_t)(settings->selected_port & 1u);
}
