#ifndef PS2TEST_STORAGE_FILESYSTEM_BROWSER_H
#define PS2TEST_STORAGE_FILESYSTEM_BROWSER_H

#include <stdint.h>

#include "hdd.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FS_BROWSER_MAX_ENTRIES 64
#define FS_BROWSER_PATH_MAX 256
#define FS_BROWSER_NAME_MAX 128
#define FS_BROWSER_HEX_LINES 16
#define FS_BROWSER_HEX_BYTES 16

typedef enum {
    FS_ENTRY_UNKNOWN = 0,
    FS_ENTRY_DIR,
    FS_ENTRY_FILE
} fs_entry_kind_t;

typedef struct {
    char name[FS_BROWSER_NAME_MAX];
    fs_entry_kind_t kind;
    uint32_t size_bytes;
} fs_dir_entry_t;

typedef struct {
    ps2test_hdd_error_t error;
    char mountpoint[64];
    char path[FS_BROWSER_PATH_MAX];
    fs_dir_entry_t entries[FS_BROWSER_MAX_ENTRIES];
    int32_t count;
    int32_t selected;
    uint8_t mounted;
} fs_browser_state_t;

typedef struct {
    int fd;
    int32_t size;
    int32_t offset;
    uint8_t open;
    ps2test_hdd_error_t error;
} fs_hex_viewer_t;

typedef struct {
    uint32_t offset;
    uint8_t bytes[FS_BROWSER_HEX_BYTES];
    uint8_t count;
} fs_hex_line_t;

void fs_browser_init(fs_browser_state_t *state);
ps2test_hdd_error_t fs_browser_mount(fs_browser_state_t *state,
                                     const ps2test_hdd_partition_t *partition);
void fs_browser_unmount(fs_browser_state_t *state);
ps2test_hdd_error_t fs_browser_refresh(fs_browser_state_t *state);
void fs_browser_move_up(fs_browser_state_t *state);
void fs_browser_move_down(fs_browser_state_t *state);
ps2test_hdd_error_t fs_browser_enter(fs_browser_state_t *state);
ps2test_hdd_error_t fs_browser_back(fs_browser_state_t *state);
const fs_dir_entry_t *fs_browser_selected(const fs_browser_state_t *state);

void fs_hex_viewer_init(fs_hex_viewer_t *viewer);
ps2test_hdd_error_t fs_hex_viewer_open(fs_hex_viewer_t *viewer,
                                       const fs_browser_state_t *browser,
                                       const char *name);
void fs_hex_viewer_close(fs_hex_viewer_t *viewer);
ps2test_hdd_error_t fs_hex_viewer_read_lines(fs_hex_viewer_t *viewer,
                                             fs_hex_line_t *lines,
                                             int32_t line_count,
                                             int32_t *out_count);
void fs_hex_viewer_format_line(const fs_hex_line_t *line, char *dst, int32_t dst_size);

#ifdef __cplusplus
}
#endif

#endif
