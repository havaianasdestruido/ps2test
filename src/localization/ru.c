#include "localization.h"

/*
 * Russian translations, UTF-8.
 * Renderer uses embedded 8x8 glyphs generated from Noto Sans.
 */
const char *const LOC_TABLE_RU[(int)LOC_STR_COUNT_SENTINEL] = {
    [LOC_STR_APP_TITLE] = "PS2TEST",
    [LOC_STR_APP_PORT] = "Порт",
    [LOC_STR_APP_CONNECTED] = "Подключён",
    [LOC_STR_APP_DISCONNECTED] = "Отключён",
    [LOC_STR_APP_UNAVAILABLE] = "Недоступно",
    [LOC_STR_APP_EXIT_HINT] = "SELECT+START: Выход",

    [LOC_STR_HELP_TITLE] = "Справка / Управление",
    [LOC_STR_HELP_NAVIGATION] = "Используйте геймпад для навигации и тестов",
    [LOC_STR_HELP_EXIT] = "SELECT+START: выйти из программы",
    [LOC_STR_HELP_PORT_SWITCH] = "L1/R1: экран  ВЛЕВО/ВПРАВО: порт",
    [LOC_STR_HELP_TOGGLE_RAW] = "Настройки: сырые значения",
    [LOC_STR_HELP_NEXT_LANG] = "Настройки: SQUARE следующий язык",
    [LOC_STR_HELP_TOGGLE_TITLE_SAFE] = "Настройки: безопасная область",

    [LOC_STR_SETTINGS_TITLE] = "Настройки",
    [LOC_STR_SETTINGS_LANGUAGE] = "Язык",
    [LOC_STR_SETTINGS_TITLE_SAFE] = "Безопасная область",
    [LOC_STR_SETTINGS_RAW_VALUES] = "Сырые значения",
    [LOC_STR_SETTINGS_PORT] = "Порт",
    [LOC_STR_SETTINGS_ON] = "Вкл",
    [LOC_STR_SETTINGS_OFF] = "Выкл",
    [LOC_STR_MENU_TITLE] = "Главное меню",
    [LOC_STR_MENU_CONTROLLER] = "Геймпад",
    [LOC_STR_MENU_STORAGE] = "Хранилище",
    [LOC_STR_MENU_SETTINGS] = "Настройки",
    [LOC_STR_MENU_EXIT] = "Выход",
    [LOC_STR_SETTINGS_CALIBRATION] = "Калибровка",
    [LOC_STR_SETTINGS_DEADZONE] = "Мёртвая зона",

    [LOC_STR_CONTROLLER_TITLE] = "Диагностика геймпада",
    [LOC_STR_CONTROLLER_PORT] = "Порт",
    [LOC_STR_CONTROLLER_STATE] = "Состояние",
    [LOC_STR_CONTROLLER_BUTTONS] = "Кнопки",
    [LOC_STR_CONTROLLER_ANALOG_LEFT] = "Левый стик",
    [LOC_STR_CONTROLLER_ANALOG_RIGHT] = "Правый стик",
    [LOC_STR_CONTROLLER_RAW] = "Сырое",
    [LOC_STR_CONTROLLER_NORMALIZED] = "Нормализовано",
    [LOC_STR_CONTROLLER_NO_DATA] = "Нет данных",
    [LOC_STR_CONTROLLER_UNAVAILABLE] = "Геймпад недоступен",
    [LOC_STR_STATE_OK] = "OK",
    [LOC_STR_STATE_WARN] = "Внимание",
    [LOC_STR_STATE_ERROR] = "Ошибка",
    [LOC_STR_STATE_UNKNOWN] = "Неизвестно",

    [LOC_STR_STORAGE_TITLE] = "Хранилище",
    [LOC_STR_STORAGE_MEMORY_CARD] = "Карта памяти",
    [LOC_STR_STORAGE_HDD] = "Жёсткий диск",
    [LOC_STR_STORAGE_NOT_PRESENT] = "Не обнаружено",
    [LOC_STR_STORAGE_PRESENT] = "Обнаружено",
    [LOC_STR_STORAGE_UNSUPPORTED] = "Не поддерживается",
    [LOC_STR_STORAGE_READONLY] = "Только чтение",
    [LOC_STR_STORAGE_NO_MEDIA] = "Нет носителя",
    [LOC_STR_STORAGE_ERROR] = "Ошибка хранилища",

    [LOC_STR_VIBRATION_TITLE] = "Вибрация",
    [LOC_STR_VIBRATION_SMALL] = "Малый мотор",
    [LOC_STR_VIBRATION_LARGE] = "Большой мотор",
    [LOC_STR_VIBRATION_STOP] = "Стоп",
    [LOC_STR_VIBRATION_UNAVAILABLE] = "Вибрация недоступна",

    [LOC_STR_UI_TITLE_SAFE_ON] = "Безопасная область: ВКЛ",
    [LOC_STR_UI_TITLE_SAFE_OFF] = "Безопасная область: ВЫКЛ",
    [LOC_STR_UI_PRESS_START] = "Нажмите START",
    [LOC_STR_UI_LOADING] = "Загрузка...",

    [LOC_STR_RESULTS_TITLE] = "Результаты",
    [LOC_STR_RESULTS_SUMMARY] = "Сводка",
    [LOC_STR_RESULTS_PASS] = "Норма",
    [LOC_STR_RESULTS_FAIL] = "Отклонение",
    [LOC_STR_RESULTS_NOT_TESTED] = "Не проверено",
    [LOC_STR_RESULTS_DRIFT] = "Дрейф (поведение входа)",
    [LOC_STR_RESULTS_CIRCLE] = "Точность окружности",

    [LOC_STR_ERR_GENERIC] = "Ошибка",
    [LOC_STR_ERR_NOT_INITIALIZED] = "Не инициализировано",
    [LOC_STR_ERR_HARDWARE_UNAVAILABLE] = "Оборудование недоступно",
    [LOC_STR_ERR_READ_FAILED] = "Ошибка чтения",
    [LOC_STR_ERR_UNSUPPORTED_FORMAT] = "Неподдерживаемый формат"
};
