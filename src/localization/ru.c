#include "localization.h"

/*
 * Russian translations (UTF-8).
 * Renderer/font must support Cyrillic glyphs; otherwise output may be unreadable
 * on real hardware. This is a localization-data requirement, not a rendering claim.
 */
const char *const LOC_TABLE_RU[(int)LOC_STR_COUNT_SENTINEL] = {
    /* Core/app */
    [LOC_STR_APP_TITLE] = "PS2TEST",
    [LOC_STR_APP_PORT] = "Порт",
    [LOC_STR_APP_CONNECTED] = "Подключен",
    [LOC_STR_APP_DISCONNECTED] = "Отключен",
    [LOC_STR_APP_UNAVAILABLE] = "Недоступно",
    [LOC_STR_APP_EXIT_HINT] = "SELECT+START: Выход",

    /* Help/navigation */
    [LOC_STR_HELP_TITLE] = "Справка / Управление",
    [LOC_STR_HELP_NAVIGATION] = "Используйте геймпад для навигации и теста",
    [LOC_STR_HELP_EXIT] = "SELECT+START: Выход из приложения",
    [LOC_STR_HELP_PORT_SWITCH] = "L1/R1 или ВЛЕВО/ВПРАВО: Сменить порт",
    [LOC_STR_HELP_TOGGLE_RAW] = "TRIANGLE: Показать/скрыть raw значения",
    [LOC_STR_HELP_NEXT_LANG] = "SQUARE: Следующий язык",
    [LOC_STR_HELP_TOGGLE_TITLE_SAFE] = "CIRCLE: Безопасная зона экрана",

    /* Settings/menu */
    [LOC_STR_SETTINGS_TITLE] = "Настройки",
    [LOC_STR_SETTINGS_LANGUAGE] = "Язык",
    [LOC_STR_SETTINGS_TITLE_SAFE] = "Безопасная зона",
    [LOC_STR_SETTINGS_RAW_VALUES] = "Raw значения",
    [LOC_STR_SETTINGS_PORT] = "Порт",
    [LOC_STR_SETTINGS_ON] = "Вкл",
    [LOC_STR_SETTINGS_OFF] = "Выкл",
    [LOC_STR_MENU_TITLE] = "Главное меню",
    [LOC_STR_MENU_CONTROLLER] = "Контроллер",
    [LOC_STR_MENU_STORAGE] = "Хранилище",
    [LOC_STR_MENU_SETTINGS] = "Настройки",
    [LOC_STR_MENU_EXIT] = "Выход",

    /* Controller/states */
    [LOC_STR_CONTROLLER_TITLE] = "Диагностика контроллера",
    [LOC_STR_CONTROLLER_PORT] = "Порт",
    [LOC_STR_CONTROLLER_STATE] = "Состояние",
    [LOC_STR_CONTROLLER_BUTTONS] = "Кнопки",
    [LOC_STR_CONTROLLER_ANALOG_LEFT] = "Левый стик",
    [LOC_STR_CONTROLLER_ANALOG_RIGHT] = "Правый стик",
    [LOC_STR_CONTROLLER_RAW] = "Raw",
    [LOC_STR_CONTROLLER_NORMALIZED] = "Нормализовано",
    [LOC_STR_CONTROLLER_NO_DATA] = "Нет данных",
    [LOC_STR_CONTROLLER_UNAVAILABLE] = "Контроллер недоступен",
    [LOC_STR_STATE_OK] = "OK",
    [LOC_STR_STATE_WARN] = "Предупреждение",
    [LOC_STR_STATE_ERROR] = "Ошибка",
    [LOC_STR_STATE_UNKNOWN] = "Неизвестно",

    /* Storage */
    [LOC_STR_STORAGE_TITLE] = "Хранилище",
    [LOC_STR_STORAGE_MEMORY_CARD] = "Карта памяти",
    [LOC_STR_STORAGE_HDD] = "HDD",
    [LOC_STR_STORAGE_NOT_PRESENT] = "Отсутствует",
    [LOC_STR_STORAGE_PRESENT] = "Обнаружено",
    [LOC_STR_STORAGE_UNSUPPORTED] = "Не поддерживается",
    [LOC_STR_STORAGE_READONLY] = "Только чтение",
    [LOC_STR_STORAGE_NO_MEDIA] = "Нет носителя",
    [LOC_STR_STORAGE_ERROR] = "Ошибка хранилища",

    /* Vibration */
    [LOC_STR_VIBRATION_TITLE] = "Вибрация",
    [LOC_STR_VIBRATION_SMALL] = "Малый мотор",
    [LOC_STR_VIBRATION_LARGE] = "Большой мотор",
    [LOC_STR_VIBRATION_STOP] = "Стоп",
    [LOC_STR_VIBRATION_UNAVAILABLE] = "Вибрация недоступна",

    /* Graphics/UI */
    [LOC_STR_UI_TITLE_SAFE_ON] = "Безопасная зона: ВКЛ",
    [LOC_STR_UI_TITLE_SAFE_OFF] = "Безопасная зона: ВЫКЛ",
    [LOC_STR_UI_PRESS_START] = "Нажмите START",
    [LOC_STR_UI_LOADING] = "Загрузка...",

    /* Results */
    [LOC_STR_RESULTS_TITLE] = "Результаты",
    [LOC_STR_RESULTS_SUMMARY] = "Сводка",
    [LOC_STR_RESULTS_PASS] = "Пройдено",
    [LOC_STR_RESULTS_FAIL] = "Не пройдено",
    [LOC_STR_RESULTS_NOT_TESTED] = "Не тестировалось",
    [LOC_STR_RESULTS_DRIFT] = "Наблюдается дрейф (поведение ввода)",
    [LOC_STR_RESULTS_CIRCLE] = "Точность круга",

    /* Errors */
    [LOC_STR_ERR_GENERIC] = "Ошибка",
    [LOC_STR_ERR_NOT_INITIALIZED] = "Не инициализировано",
    [LOC_STR_ERR_HARDWARE_UNAVAILABLE] = "Оборудование недоступно",
    [LOC_STR_ERR_READ_FAILED] = "Ошибка чтения",
    [LOC_STR_ERR_UNSUPPORTED_FORMAT] = "Неподдерживаемый формат"
};
