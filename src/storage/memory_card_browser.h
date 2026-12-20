#ifndef PS2TEST_STORAGE_MEMORY_CARD_BROWSER_H
#define PS2TEST_STORAGE_MEMORY_CARD_BROWSER_H

#include <stdint.h>

#include "memory_card.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MC_BROWSER_MAX_ENTRIES 64
#define MC_BROWSER_NAME_MAX 64
#define MC_BROWSER_PATH_MAX 256

typedef enum {
    MC_ENTRY_UNKNOWN = 0,
    MC_ENTRY_DIR,
    MC_ENTRY_FILE
} mc_entry_kind_t;

typedef struct {
    char name[MC_BROWSER_NAME_MAX];
    mc_entry_kind_t kind;
    uint32_t size_bytes;
    uint16_t mode;     /* raw attributes/mode when available */
    uint8_t has_stat;
} mc_dir_entry_t;

typedef struct {
    uint16_t flags;
    char title[32];
    char title2[32];
    char icon_name[32];
    uint8_t present;
} mc_icon_sys_info_t;

typedef struct {
    mc_slot_t slot;
    char current_path[MC_BROWSER_PATH_MAX]; /* e.g. "/" or "/BASLUS-00000/" */
    mc_dir_entry_t entries[MC_BROWSER_MAX_ENTRIES];
    int32_t entry_count;
    int32_t selected_index;
    int32_t scroll_offset;
    mc_error_t last_error;
} mc_browser_state_t;

/* Initialize browser state for a card slot. Does not read from card. */
void mc_browser_init(mc_browser_state_t* state, mc_slot_t slot);

/* List directory contents for the current path (read-only). Uses mcGetDir + mcSync on PS2. */
mc_error_t mc_browser_refresh(mc_browser_state_t* state);

/* Navigation helpers (no card I/O). */
void mc_browser_move_up(mc_browser_state_t* state);
void mc_browser_move_down(mc_browser_state_t* state);
void mc_browser_page_up(mc_browser_state_t* state, int32_t page_size);
void mc_browser_page_down(mc_browser_state_t* state, int32_t page_size);

/* Enter selected directory (read-only). Updates path and refreshes. */
mc_error_t mc_browser_enter(mc_browser_state_t* state);

/* Go to parent directory and refresh. */
mc_error_t mc_browser_back(mc_browser_state_t* state);

/* Parse icon.sys metadata from a save directory path when reliable.
 * path must point to a save directory (e.g. "/BASLUS-00000/").
 * Read-only: opens file for read and closes it. */
mc_error_t mc_browser_read_icon_sys(mc_slot_t slot, const char* save_path, mc_icon_sys_info_t* out_info);

/* Get currently selected entry (or NULL). */
const mc_dir_entry_t* mc_browser_selected(const mc_browser_state_t* state);

#ifdef __cplusplus
}
#endif

#endif /* PS2TEST_STORAGE_MEMORY_CARD_BROWSER_H */
