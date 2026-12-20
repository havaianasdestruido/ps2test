#ifndef PS2TEST_STORAGE_FILE_VIEWER_H
#define PS2TEST_STORAGE_FILE_VIEWER_H

#include <stdint.h>

#include "memory_card.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FV_MAX_PATH 256
#define FV_LINE_BYTES 16
#define FV_MAX_LINES 16

typedef struct {
    uint32_t offset;
    uint8_t bytes[FV_LINE_BYTES];
    uint8_t valid_count; /* 0..16 */
} fv_hex_line_t;

typedef struct {
    mc_slot_t slot;
    char path[FV_MAX_PATH];
    int32_t fd;               /* libmc fd when open, -1 otherwise */
    int32_t file_size;
    int32_t offset;           /* current read offset */
    uint32_t bytes_read_total;
    mc_error_t last_error;
    uint8_t is_open;
} file_viewer_t;

/* Initialize viewer state (no file I/O). */
void file_viewer_init(file_viewer_t* viewer, mc_slot_t slot);

/* Open a file for read-only viewing. Path is MC-relative (e.g. "/BASLUS-00000/icon.sys"). */
mc_error_t file_viewer_open(file_viewer_t* viewer, const char* path);

/* Close an open file (read-only). */
mc_error_t file_viewer_close(file_viewer_t* viewer);

/* Read up to line_count lines (16 bytes each) at current offset into out_lines.
 * out_count receives number of lines produced. Advances offset by bytes read. */
mc_error_t file_viewer_read_lines(file_viewer_t* viewer, fv_hex_line_t* out_lines,
                                  int32_t line_count, int32_t* out_count);

/* Seek to absolute offset (clamped to file size). */
mc_error_t file_viewer_seek(file_viewer_t* viewer, int32_t offset);

/* Progress in permille (0..1000). Returns 0 if size unknown/zero. */
uint16_t file_viewer_progress_permille(const file_viewer_t* viewer);

/* Format one line to "OOOOOOOO: HH HH ...  |ASCII........|"
 * dst must be large enough (>= 80 bytes recommended). */
void file_viewer_format_line(const fv_hex_line_t* line, char* dst, int32_t dst_size);

#ifdef __cplusplus
}
#endif

#endif /* PS2TEST_STORAGE_FILE_VIEWER_H */
