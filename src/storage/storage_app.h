#ifndef PS2TEST_STORAGE_APP_H
#define PS2TEST_STORAGE_APP_H

#include <stdint.h>

#include "memory_card.h"
#include "memory_card_browser.h"
#include "file_viewer.h"
#include "hdd.h"
#include "filesystem_browser.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    PS2TEST_STORAGE_VIEW_CARDS = 0,
    PS2TEST_STORAGE_VIEW_HDD
} PS2TestStorageView;

typedef struct {
    uint8_t initialized;
    PS2TestStorageView view;
    mc_card_info_t cards[MC_SLOT_COUNT];
    mc_browser_state_t mc_browser;
    file_viewer_t mc_viewer;
    fv_hex_line_t mc_viewer_lines[FV_MAX_LINES];
    int32_t mc_viewer_line_count;
    int32_t mc_viewer_page_offset;
    uint8_t mc_viewer_open;
    ps2test_hdd_state_t hdd;
    fs_browser_state_t fs_browser;
    fs_hex_viewer_t fs_viewer;
    fs_hex_line_t fs_viewer_lines[FS_BROWSER_HEX_LINES];
    int32_t fs_viewer_line_count;
    uint8_t fs_viewer_open;
} PS2TestStorageState;

const PS2TestStorageState *ps2test_storage_state(void);

#ifdef __cplusplus
}
#endif

#endif
