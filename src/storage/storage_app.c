#include "storage_app.h"
#include "../app/app.h"

#include <stdio.h>
#include <string.h>

#define STORAGE_PAD_SELECT 0x0001u
#define STORAGE_PAD_L3     0x0002u
#define STORAGE_PAD_R3     0x0004u
#define STORAGE_PAD_START  0x0008u
#define STORAGE_PAD_UP     0x0010u
#define STORAGE_PAD_RIGHT  0x0020u
#define STORAGE_PAD_DOWN   0x0040u
#define STORAGE_PAD_LEFT   0x0080u
#define STORAGE_PAD_CROSS  0x4000u
#define STORAGE_PAD_CIRCLE 0x2000u
#define STORAGE_PAD_TRIANGLE 0x1000u
#define STORAGE_PAD_SQUARE 0x8000u

static PS2TestStorageState g_storage;
static uint32_t g_prev_buttons;

const PS2TestStorageState *ps2test_storage_state(void)
{
    return &g_storage;
}

void ps2test_storage_init(PS2TestAppState *state)
{
    memset(&g_storage, 0, sizeof(g_storage));
    g_prev_buttons = 0xFFFFFFFFu;
    g_storage.view = PS2TEST_STORAGE_VIEW_CARDS;
    g_storage.mc_viewer_open = 0;
    g_storage.fs_viewer_open = 0;

    mc_browser_init(&g_storage.mc_browser, MC_SLOT_PORT0);
    file_viewer_init(&g_storage.mc_viewer, MC_SLOT_PORT0);
    fs_browser_init(&g_storage.fs_browser);
    fs_hex_viewer_init(&g_storage.fs_viewer);

    (void)mc_diag_init();
    (void)mc_diag_query_all(g_storage.cards);
    (void)ps2test_hdd_diag_init(&g_storage.hdd);

    g_storage.initialized = 1;
    if (state != NULL) {
        app_mark_module(state, PS2TEST_MODULE_STORAGE);
    }
}

void ps2test_storage_shutdown(PS2TestAppState *state)
{
    (void)state;
    if (g_storage.mc_viewer_open) {
        file_viewer_close(&g_storage.mc_viewer);
        g_storage.mc_viewer_open = 0;
    }
    if (g_storage.fs_viewer_open) {
        fs_hex_viewer_close(&g_storage.fs_viewer);
        g_storage.fs_viewer_open = 0;
    }
    fs_browser_unmount(&g_storage.fs_browser);
    mc_diag_shutdown();
    g_storage.initialized = 0;
}

static void mc_viewer_reload_page(int32_t page_offset)
{
    int32_t count = 0;
    if (page_offset < 0) {
        page_offset = 0;
    }
    g_storage.mc_viewer_line_count = 0;
    if (file_viewer_seek(&g_storage.mc_viewer, page_offset) != MC_ERR_NONE) {
        return;
    }
    g_storage.mc_viewer_page_offset = g_storage.mc_viewer.offset;
    if (file_viewer_read_lines(&g_storage.mc_viewer, g_storage.mc_viewer_lines,
                               FV_MAX_LINES, &count) == MC_ERR_NONE) {
        g_storage.mc_viewer_line_count = count;
    }
}

static void fs_viewer_reload_page(void)
{
    int32_t count = 0;
    g_storage.fs_viewer_line_count = 0;
    if (fs_hex_viewer_read_lines(&g_storage.fs_viewer, g_storage.fs_viewer_lines,
                                 FS_BROWSER_HEX_LINES, &count) == PS2TEST_HDD_ERR_NONE) {
        g_storage.fs_viewer_line_count = count;
    }
}

static void join_mc_path(char *dst, size_t dstsz, const char *base, const char *name)
{
    size_t len;
    char trimmed[MC_BROWSER_PATH_MAX];
    if (dst == NULL || dstsz == 0) {
        return;
    }
    snprintf(trimmed, sizeof(trimmed), "%s", (base != NULL && base[0] != '\0') ? base : "/");
    len = strlen(trimmed);
    while (len > 1 && trimmed[len - 1] == '/') {
        trimmed[--len] = '\0';
    }
    if (strcmp(trimmed, "/") == 0) {
        snprintf(dst, dstsz, "/%s", name);
    } else {
        snprintf(dst, dstsz, "%s/%s", trimmed, name);
    }
}

void ps2test_storage_input(PS2TestAppState *state, uint32_t buttons)
{
    uint32_t pressed;
    uint8_t slot;

    if (!g_storage.initialized || state == NULL) {
        g_prev_buttons = buttons;
        return;
    }
    /* Active-low pad bits. Ignore zero (no data / disconnected). */
    if (buttons == 0u) {
        g_prev_buttons = buttons;
        return;
    }
    pressed = (~buttons) & g_prev_buttons;
    g_prev_buttons = buttons;

    if (pressed & STORAGE_PAD_L3) {
        g_storage.view = (g_storage.view == PS2TEST_STORAGE_VIEW_CARDS)
            ? PS2TEST_STORAGE_VIEW_HDD : PS2TEST_STORAGE_VIEW_CARDS;
        return;
    }

    if (g_storage.view == PS2TEST_STORAGE_VIEW_CARDS) {
        slot = (uint8_t)settings_port(&state->settings);
        if (g_storage.mc_viewer_open) {
            if (pressed & STORAGE_PAD_CIRCLE) {
                file_viewer_close(&g_storage.mc_viewer);
                g_storage.mc_viewer_open = 0;
                g_storage.mc_viewer_line_count = 0;
                g_storage.mc_viewer_page_offset = 0;
            } else if (pressed & STORAGE_PAD_UP) {
                mc_viewer_reload_page(g_storage.mc_viewer_page_offset - 128);
            } else if (pressed & STORAGE_PAD_DOWN) {
                mc_viewer_reload_page(g_storage.mc_viewer_page_offset + 128);
            }
            return;
        }
        if (g_storage.mc_browser.slot != (mc_slot_t)slot) {
            mc_browser_init(&g_storage.mc_browser, (mc_slot_t)slot);
            (void)mc_browser_refresh(&g_storage.mc_browser);
        }
        if (pressed & STORAGE_PAD_UP) mc_browser_move_up(&g_storage.mc_browser);
        if (pressed & STORAGE_PAD_DOWN) mc_browser_move_down(&g_storage.mc_browser);
        if (pressed & STORAGE_PAD_CROSS) {
            const mc_dir_entry_t *entry = mc_browser_selected(&g_storage.mc_browser);
            if (entry != NULL && entry->kind == MC_ENTRY_DIR) {
                (void)mc_browser_enter(&g_storage.mc_browser);
            } else if (entry != NULL && entry->kind == MC_ENTRY_FILE) {
                char path[MC_BROWSER_PATH_MAX];
                join_mc_path(path, sizeof(path), g_storage.mc_browser.current_path, entry->name);
                file_viewer_init(&g_storage.mc_viewer, (mc_slot_t)slot);
                if (file_viewer_open(&g_storage.mc_viewer, path) == MC_ERR_NONE) {
                    g_storage.mc_viewer_open = 1;
                    mc_viewer_reload_page(0);
                }
            }
        }
        if (pressed & STORAGE_PAD_CIRCLE) {
            (void)mc_browser_back(&g_storage.mc_browser);
        }
        if (pressed & STORAGE_PAD_SQUARE) {
            (void)mc_diag_query_all(g_storage.cards);
            (void)mc_browser_refresh(&g_storage.mc_browser);
        }
        return;
    }

    /* HDD view */
    if (g_storage.fs_viewer_open) {
        if (pressed & STORAGE_PAD_CIRCLE) {
            fs_hex_viewer_close(&g_storage.fs_viewer);
            g_storage.fs_viewer_open = 0;
            g_storage.fs_viewer_line_count = 0;
        }
        return;
    }
    if (pressed & STORAGE_PAD_UP) fs_browser_move_up(&g_storage.fs_browser);
    if (pressed & STORAGE_PAD_DOWN) fs_browser_move_down(&g_storage.fs_browser);
    if (pressed & STORAGE_PAD_CROSS) {
        const fs_dir_entry_t *entry = fs_browser_selected(&g_storage.fs_browser);
        if (entry != NULL && entry->kind == FS_ENTRY_DIR) {
            (void)fs_browser_enter(&g_storage.fs_browser);
        } else if (entry != NULL && entry->kind == FS_ENTRY_FILE) {
            fs_hex_viewer_init(&g_storage.fs_viewer);
            if (fs_hex_viewer_open(&g_storage.fs_viewer,
                                   &g_storage.fs_browser, entry->name) == PS2TEST_HDD_ERR_NONE) {
                g_storage.fs_viewer_open = 1;
                fs_viewer_reload_page();
            }
        } else if (entry == NULL && g_storage.hdd.partition_count > 0) {
            uint8_t i;
            for (i = 0; i < g_storage.hdd.partition_count; ++i) {
                if (g_storage.hdd.partitions[i].supported) {
                    if (fs_browser_mount(&g_storage.fs_browser,
                                         &g_storage.hdd.partitions[i]) == PS2TEST_HDD_ERR_NONE) {
                        (void)fs_browser_refresh(&g_storage.fs_browser);
                    }
                    break;
                }
            }
        }
    }
    if (pressed & STORAGE_PAD_CIRCLE) {
        if (g_storage.fs_browser.mounted) {
            (void)fs_browser_back(&g_storage.fs_browser);
        }
    }
    if (pressed & STORAGE_PAD_TRIANGLE) {
        fs_browser_unmount(&g_storage.fs_browser);
    }
    if (pressed & STORAGE_PAD_SQUARE) {
        (void)ps2test_hdd_diag_refresh(&g_storage.hdd);
    }
}
