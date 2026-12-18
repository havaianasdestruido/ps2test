#include "localization.h"

/*
 * Portuguese (Brazil) translations (UTF-8).
 * Renderer/font must support accented Latin glyphs used here (e.g. ç, ã, é, á,
 * õ, ê). Otherwise output may be unreadable on real hardware. This is a
 * localization-data requirement, not a rendering claim.
 */
const char *const LOC_TABLE_PT_BR[(int)LOC_STR_COUNT_SENTINEL] = {
    /* Core/app */
    [LOC_STR_APP_TITLE] = "PS2TEST",
    [LOC_STR_APP_PORT] = "Porta",
    [LOC_STR_APP_CONNECTED] = "Conectado",
    [LOC_STR_APP_DISCONNECTED] = "Desconectado",
    [LOC_STR_APP_UNAVAILABLE] = "Indisponível",
    [LOC_STR_APP_EXIT_HINT] = "SELECT+START: Sair",

    /* Help/navigation */
    [LOC_STR_HELP_TITLE] = "Ajuda / Controles",
    [LOC_STR_HELP_NAVIGATION] = "Use o controle para navegar e testar",
    [LOC_STR_HELP_EXIT] = "SELECT+START: Sair do aplicativo",
    [LOC_STR_HELP_PORT_SWITCH] = "L1/R1 ou ESQ/DIR: Trocar porta",
    [LOC_STR_HELP_TOGGLE_RAW] = "TRIANGLE: Mostrar/ocultar valores brutos",
    [LOC_STR_HELP_NEXT_LANG] = "SQUARE: Próximo idioma",
    [LOC_STR_HELP_TOGGLE_TITLE_SAFE] = "CIRCLE: Alternar área segura",

    /* Settings/menu */
    [LOC_STR_SETTINGS_TITLE] = "Configurações",
    [LOC_STR_SETTINGS_LANGUAGE] = "Idioma",
    [LOC_STR_SETTINGS_TITLE_SAFE] = "Área segura",
    [LOC_STR_SETTINGS_RAW_VALUES] = "Valores brutos",
    [LOC_STR_SETTINGS_PORT] = "Porta",
    [LOC_STR_SETTINGS_ON] = "Ligado",
    [LOC_STR_SETTINGS_OFF] = "Desligado",
    [LOC_STR_MENU_TITLE] = "Menu principal",
    [LOC_STR_MENU_CONTROLLER] = "Controle",
    [LOC_STR_MENU_STORAGE] = "Armazenamento",
    [LOC_STR_MENU_SETTINGS] = "Configurações",
    [LOC_STR_MENU_EXIT] = "Sair",

    /* Controller/states */
    [LOC_STR_CONTROLLER_TITLE] = "Diagnóstico do controle",
    [LOC_STR_CONTROLLER_PORT] = "Porta",
    [LOC_STR_CONTROLLER_STATE] = "Estado",
    [LOC_STR_CONTROLLER_BUTTONS] = "Botões",
    [LOC_STR_CONTROLLER_ANALOG_LEFT] = "Analógico esquerdo",
    [LOC_STR_CONTROLLER_ANALOG_RIGHT] = "Analógico direito",
    [LOC_STR_CONTROLLER_RAW] = "Bruto",
    [LOC_STR_CONTROLLER_NORMALIZED] = "Normalizado",
    [LOC_STR_CONTROLLER_NO_DATA] = "Sem dados",
    [LOC_STR_CONTROLLER_UNAVAILABLE] = "Controle indisponível",
    [LOC_STR_STATE_OK] = "OK",
    [LOC_STR_STATE_WARN] = "Aviso",
    [LOC_STR_STATE_ERROR] = "Erro",
    [LOC_STR_STATE_UNKNOWN] = "Desconhecido",

    /* Storage */
    [LOC_STR_STORAGE_TITLE] = "Armazenamento",
    [LOC_STR_STORAGE_MEMORY_CARD] = "Memory Card",
    [LOC_STR_STORAGE_HDD] = "HDD",
    [LOC_STR_STORAGE_NOT_PRESENT] = "Não presente",
    [LOC_STR_STORAGE_PRESENT] = "Presente",
    [LOC_STR_STORAGE_UNSUPPORTED] = "Não suportado",
    [LOC_STR_STORAGE_READONLY] = "Somente leitura",
    [LOC_STR_STORAGE_NO_MEDIA] = "Sem mídia",
    [LOC_STR_STORAGE_ERROR] = "Erro de armazenamento",

    /* Vibration */
    [LOC_STR_VIBRATION_TITLE] = "Vibração",
    [LOC_STR_VIBRATION_SMALL] = "Motor pequeno",
    [LOC_STR_VIBRATION_LARGE] = "Motor grande",
    [LOC_STR_VIBRATION_STOP] = "Parar",
    [LOC_STR_VIBRATION_UNAVAILABLE] = "Vibração indisponível",

    /* Graphics/UI */
    [LOC_STR_UI_TITLE_SAFE_ON] = "Área segura: LIGADA",
    [LOC_STR_UI_TITLE_SAFE_OFF] = "Área segura: DESLIGADA",
    [LOC_STR_UI_PRESS_START] = "Pressione START",
    [LOC_STR_UI_LOADING] = "Carregando...",

    /* Results */
    [LOC_STR_RESULTS_TITLE] = "Resultados",
    [LOC_STR_RESULTS_SUMMARY] = "Resumo",
    [LOC_STR_RESULTS_PASS] = "Aprovado",
    [LOC_STR_RESULTS_FAIL] = "Falhou",
    [LOC_STR_RESULTS_NOT_TESTED] = "Não testado",
    [LOC_STR_RESULTS_DRIFT] = "Drift observado (comportamento de entrada)",
    [LOC_STR_RESULTS_CIRCLE] = "Precisão do círculo",

    /* Errors */
    [LOC_STR_ERR_GENERIC] = "Erro",
    [LOC_STR_ERR_NOT_INITIALIZED] = "Não inicializado",
    [LOC_STR_ERR_HARDWARE_UNAVAILABLE] = "Hardware indisponível",
    [LOC_STR_ERR_READ_FAILED] = "Falha na leitura",
    [LOC_STR_ERR_UNSUPPORTED_FORMAT] = "Formato não suportado"
};
