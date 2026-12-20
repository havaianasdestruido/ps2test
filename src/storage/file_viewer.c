#include "file_viewer.h"

#include <stdio.h>
#include <string.h>

#ifdef __PS2__
#include <libmc.h>
#include <kernel.h>
#endif

static int32_t clamp_offset(int32_t off, int32_t size)
{
    if (off < 0) {
        return 0;
    }
    if (size >= 0 && off > size) {
        return size;
    }
    return off;
}

void file_viewer_init(file_viewer_t* viewer, mc_slot_t slot)
{
    if (viewer == NULL) {
        return;
    }
    memset(viewer, 0, sizeof(*viewer));
    viewer->slot = slot;
    viewer->fd = -1;
    viewer->file_size = -1;
    viewer->offset = 0;
    viewer->bytes_read_total = 0;
    viewer->last_error = MC_ERR_NONE;
    viewer->is_open = 0;
}

mc_error_t file_viewer_open(file_viewer_t* viewer, const char* path)
{
    if (viewer == NULL || path == NULL || path[0] == '\0') {
        return MC_ERR_INVALID_ARG;
    }

#ifdef __PS2__
    {
        int port = (viewer->slot == MC_SLOT_PORT0) ? 0 : 1;
        int ret;
        int cmd_ret = 0;
        int fd;

        /* Close previous if any. */
        if (viewer->is_open) {
            (void)file_viewer_close(viewer);
        }

        memset(viewer, 0, sizeof(*viewer));
        viewer->slot = (mc_slot_t)((port == 0) ? MC_SLOT_PORT0 : MC_SLOT_PORT1);
        viewer->fd = -1;
        viewer->file_size = -1;
        viewer->offset = 0;
        strncpy(viewer->path, path, sizeof(viewer->path) - 1);
        viewer->path[sizeof(viewer->path) - 1] = '\0';

        /* Open read-only. */
        ret = mcOpen(port, 0, viewer->path, 1);
        if (ret < 0) {
            viewer->last_error = MC_ERR_IO;
            return MC_ERR_IO;
        }
        if (mcSync(0, NULL, &cmd_ret) < 0 || cmd_ret < 0) {
            viewer->last_error = MC_ERR_IO;
            return MC_ERR_IO;
        }
        fd = cmd_ret;
        viewer->fd = fd;
        viewer->is_open = 1;

        /* Determine size by seeking to end then back to 0 (read-only). */
        ret = mcSeek(fd, 0, 2 /* SEEK_END */);
        if (ret >= 0 && mcSync(0, NULL, &cmd_ret) >= 0 && cmd_ret >= 0) {
            viewer->file_size = cmd_ret;
            ret = mcSeek(fd, 0, 0 /* SEEK_SET */);
            if (ret >= 0) {
                (void)mcSync(0, NULL, &cmd_ret);
            } else {
                /* size known but seek back failed; close */
                viewer->last_error = MC_ERR_IO;
                (void)file_viewer_close(viewer);
                return MC_ERR_IO;
            }
        } else {
            /* Unknown size; keep -1 and continue from offset 0. */
            viewer->file_size = -1;
        }

        viewer->last_error = MC_ERR_NONE;
        return MC_ERR_NONE;
    }
#else
    (void)path;
    viewer->last_error = MC_ERR_NOT_INIT;
    return MC_ERR_NOT_INIT;
#endif
}

mc_error_t file_viewer_close(file_viewer_t* viewer)
{
    if (viewer == NULL) {
        return MC_ERR_INVALID_ARG;
    }

#ifdef __PS2__
    if (viewer->is_open && viewer->fd >= 0) {
        int cmd_ret = 0;
        int ret = mcClose(viewer->fd);
        (void)ret;
        (void)mcSync(0, NULL, &cmd_ret);
    }
#endif

    viewer->fd = -1;
    viewer->is_open = 0;
    return MC_ERR_NONE;
}

mc_error_t file_viewer_seek(file_viewer_t* viewer, int32_t offset)
{
    if (viewer == NULL) {
        return MC_ERR_INVALID_ARG;
    }
    if (!viewer->is_open) {
        viewer->last_error = MC_ERR_NOT_INIT;
        return MC_ERR_NOT_INIT;
    }

    viewer->offset = clamp_offset(offset, viewer->file_size);

#ifdef __PS2__
    {
        int cmd_ret = 0;
        int ret = mcSeek(viewer->fd, viewer->offset, 0 /* SEEK_SET */);
        if (ret < 0) {
            viewer->last_error = MC_ERR_IO;
            return MC_ERR_IO;
        }
        if (mcSync(0, NULL, &cmd_ret) < 0 || cmd_ret < 0) {
            viewer->last_error = MC_ERR_IO;
            return MC_ERR_IO;
        }
        viewer->offset = cmd_ret;
    }
#endif

    viewer->last_error = MC_ERR_NONE;
    return MC_ERR_NONE;
}

mc_error_t file_viewer_read_lines(file_viewer_t* viewer, fv_hex_line_t* out_lines,
                                  int32_t line_count, int32_t* out_count)
{
    int32_t lines = 0;
    int32_t i;

    if (out_count != NULL) {
        *out_count = 0;
    }
    if (viewer == NULL || out_lines == NULL || line_count <= 0) {
        return MC_ERR_INVALID_ARG;
    }
    if (!viewer->is_open) {
        viewer->last_error = MC_ERR_NOT_INIT;
        return MC_ERR_NOT_INIT;
    }

    for (i = 0; i < line_count; i++) {
        memset(&out_lines[i], 0, sizeof(out_lines[i]));
        out_lines[i].offset = (uint32_t)viewer->offset;
    }

#ifdef __PS2__
    for (i = 0; i < line_count; i++) {
        uint8_t buf[FV_LINE_BYTES];
        int ret;
        int cmd_ret = 0;
        int nread;

        if (viewer->file_size >= 0 && viewer->offset >= viewer->file_size) {
            break;
        }

        ret = mcRead(viewer->fd, buf, FV_LINE_BYTES);
        if (ret < 0) {
            viewer->last_error = MC_ERR_IO;
            break;
        }
        if (mcSync(0, NULL, &cmd_ret) < 0 || cmd_ret < 0) {
            viewer->last_error = MC_ERR_IO;
            break;
        }
        nread = cmd_ret;
        if (nread <= 0) {
            break;
        }

        out_lines[lines].offset = (uint32_t)viewer->offset;
        memcpy(out_lines[lines].bytes, buf, (size_t)nread);
        out_lines[lines].valid_count = (uint8_t)nread;

        viewer->offset += nread;
        viewer->bytes_read_total += (uint32_t)nread;
        lines++;

        if (nread < FV_LINE_BYTES) {
            break; /* EOF */
        }
    }
#else
    (void)i;
    viewer->last_error = MC_ERR_NOT_INIT;
    return MC_ERR_NOT_INIT;
#endif

    if (out_count != NULL) {
        *out_count = lines;
    }
    if (viewer->last_error != MC_ERR_NONE && lines == 0) {
        return viewer->last_error;
    }
    return MC_ERR_NONE;
}

uint16_t file_viewer_progress_permille(const file_viewer_t* viewer)
{
    uint32_t p;
    if (viewer == NULL) {
        return 0;
    }
    if (viewer->file_size <= 0) {
        return 0;
    }
    if (viewer->offset <= 0) {
        return 0;
    }
    if (viewer->offset >= viewer->file_size) {
        return 1000;
    }
    p = (uint32_t)(((uint64_t)viewer->offset * 1000u) / (uint32_t)viewer->file_size);
    if (p > 1000u) {
        p = 1000u;
    }
    return (uint16_t)p;
}

void file_viewer_format_line(const fv_hex_line_t* line, char* dst, int32_t dst_size)
{
    int32_t pos = 0;
    int32_t i;

    if (dst == NULL || dst_size <= 0) {
        return;
    }
    dst[0] = '\0';
    if (line == NULL) {
        return;
    }

    pos += snprintf(dst + pos, (size_t)(dst_size - pos), "%08X: ", (unsigned int)line->offset);
    if (pos >= dst_size) {
        dst[dst_size - 1] = '\0';
        return;
    }

    for (i = 0; i < FV_LINE_BYTES; i++) {
        if (pos + 4 >= dst_size) {
            break;
        }
        if (i < line->valid_count) {
            pos += snprintf(dst + pos, (size_t)(dst_size - pos), "%02X ", (unsigned int)line->bytes[i]);
        } else {
            pos += snprintf(dst + pos, (size_t)(dst_size - pos), "   ");
        }
    }

    if (pos + 2 < dst_size) {
        pos += snprintf(dst + pos, (size_t)(dst_size - pos), " |");
    }
    for (i = 0; i < FV_LINE_BYTES && (pos + 2) < dst_size; i++) {
        unsigned char c = (i < line->valid_count) ? line->bytes[i] : (unsigned char)' ';
        if (i >= line->valid_count) {
            dst[pos++] = ' ';
        } else if (c >= 32 && c <= 126) {
            dst[pos++] = (char)c;
        } else {
            dst[pos++] = '.';
        }
        dst[pos] = '\0';
    }
    if (pos + 2 < dst_size) {
        dst[pos++] = '|';
        dst[pos] = '\0';
    }
}
