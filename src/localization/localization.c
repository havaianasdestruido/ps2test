#include <stddef.h>

#include "localization.h"

/* Extern language tables defined in en.c, ru.c, pt_br.c */
extern const char *const LOC_TABLE_EN[(int)LOC_STR_COUNT_SENTINEL];
extern const char *const LOC_TABLE_RU[(int)LOC_STR_COUNT_SENTINEL];
extern const char *const LOC_TABLE_PT_BR[(int)LOC_STR_COUNT_SENTINEL];

static LocLanguage g_loc_lang = LOC_LANG_EN;

static const char *const *get_table(LocLanguage lang)
{
    switch (lang) {
    case LOC_LANG_RU:
        return LOC_TABLE_RU;
    case LOC_LANG_PT_BR:
        return LOC_TABLE_PT_BR;
    case LOC_LANG_EN:
    default:
        return LOC_TABLE_EN;
    }
}

void loc_set_language(LocLanguage lang)
{
    if ((int)lang < 0 || lang >= LOC_LANG_COUNT) {
        g_loc_lang = LOC_LANG_EN;
    } else {
        g_loc_lang = lang;
    }
}

LocLanguage loc_get_language(void)
{
    return g_loc_lang;
}

const char *loc_get(uint16_t id)
{
    const char *const *tbl;
    int idx = (int)id;

    if (idx < 0 || idx >= (int)LOC_STR_COUNT_SENTINEL) {
        return "";
    }

    tbl = get_table(g_loc_lang);
    if (tbl == NULL || tbl[idx] == NULL) {
        /* Fallback to English */
        tbl = LOC_TABLE_EN;
        if (tbl == NULL || tbl[idx] == NULL) {
            return "";
        }
    }
    return tbl[idx];
}

/* Language list */
int loc_language_count(void)
{
    return (int)LOC_LANG_COUNT;
}

const char *loc_language_name(int idx)
{
    switch (idx) {
    case LOC_LANG_EN:
        return "English";
    case LOC_LANG_RU:
        return "Russian";
    case LOC_LANG_PT_BR:
        return "Portuguese (Brazil)";
    default:
        return "";
    }
}

const char *loc_language_id(int idx)
{
    switch (idx) {
    case LOC_LANG_EN:
        return "en";
    case LOC_LANG_RU:
        return "ru";
    case LOC_LANG_PT_BR:
        return "pt-BR";
    default:
        return "";
    }
}

LocLanguage loc_from_settings_language(int settings_lang)
{
    switch (settings_lang) {
    case 0: /* SETTINGS_LANG_EN */
        return LOC_LANG_EN;
    case 1: /* SETTINGS_LANG_RU */
        return LOC_LANG_RU;
    case 2: /* SETTINGS_LANG_PT_BR */
        return LOC_LANG_PT_BR;
    default:
        return LOC_LANG_EN;
    }
}

/* Strong override of core weak hook */
const char *ps2test_localize(uint16_t string_id)
{
    return loc_get(string_id);
}
