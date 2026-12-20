#include "filesystem_browser.h"

#include <stdio.h>
#include <string.h>

#ifdef __PS2__
#include <fcntl.h>
#include <sys/stat.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <fileXio_rpc.h>
#include <fileXio.h>
#endif

static void copy_str(char *dst, size_t size, const char *src)
{
    if (dst == NULL || size == 0) return;
    if (src == NULL) {
        dst[0] = '\0';
        return;
    }
    snprintf(dst, size, "%s", src);
}

static void path_join(char *dst, size_t size, const char *base, const char *name)
{
    size_t n;
    if (dst == NULL || size == 0) return;
    if (base == NULL || base[0] == '\0') base = "/";
    if (name == NULL || name[0] == '\0') {
        snprintf(dst, size, "%s", base);
        return;
    }
    n = strlen(base);
    if (n > 0 && base[n - 1] == '/') {
        snprintf(dst, size, "%s%s", base, name);
    } else {
        snprintf(dst, size, "%s/%s", base, name);
    }
}

void fs_browser_init(fs_browser_state_t *state)
{
    if (state == NULL) return;
    memset(state, 0, sizeof(*state));
    state->error = PS2TEST_HDD_ERR_NOT_INIT;
    copy_str(state->path, sizeof(state->path), "/");
    state->selected = 0;
}

ps2test_hdd_error_t fs_browser_mount(fs_browser_state_t *state,
                                     const ps2test_hdd_partition_t *partition)
{
    if (state == NULL || partition == NULL || !partition->mountpoint[0]) {
        return PS2TEST_HDD_ERR_INVALID_ARG;
    }
    if (!partition->supported) {
        return PS2TEST_HDD_ERR_UNSUPPORTED;
    }

#ifdef __PS2__
    {
        int ret;
        SifLoadModule("rom0:IOMANX", 0, NULL);
        SifLoadModule("rom0:FILEXIO", 0, NULL);
        if (fileXioInit() < 0) {
            state->error = PS2TEST_HDD_ERR_UNSUPPORTED;
            return state->error;
        }
        /* Read-only mount. Never use FILEXIO_MOUNTFLAG_NORMAL. */
        ret = fileXioMount(partition->mountpoint, partition->name,
                           FILEXIO_MOUNTFLAG_READONLY);
        if (ret < 0) {
            state->error = PS2TEST_HDD_ERR_IO;
            return state->error;
        }
        copy_str(state->mountpoint, sizeof(state->mountpoint), partition->mountpoint);
        state->mounted = 1;
        copy_str(state->path, sizeof(state->path), "/");
        state->error = PS2TEST_HDD_ERR_NONE;
        return state->error;
    }
#else
    (void)state;
    (void)partition;
    return PS2TEST_HDD_ERR_UNSUPPORTED;
#endif
}

void fs_browser_unmount(fs_browser_state_t *state)
{
    if (state == NULL || !state->mounted) return;
#ifdef __PS2__
    fileXioUmount(state->mountpoint);
#endif
    state->mounted = 0;
    state->count = 0;
    state->mountpoint[0] = '\0';
    copy_str(state->path, sizeof(state->path), "/");
}

ps2test_hdd_error_t fs_browser_refresh(fs_browser_state_t *state)
{
    if (state == NULL || !state->mounted) {
        return PS2TEST_HDD_ERR_NOT_INIT;
    }
    state->count = 0;

#ifdef __PS2__
    {
        char full[FS_BROWSER_PATH_MAX];
        struct fileXioDirEntry entries[FS_BROWSER_MAX_ENTRIES];
        int ret;
        int i;
        snprintf(full, sizeof(full), "%s%s", state->mountpoint, state->path);
        memset(entries, 0, sizeof(entries));
        ret = fileXioGetdir(full, entries, FS_BROWSER_MAX_ENTRIES);
        if (ret < 0) {
            state->error = PS2TEST_HDD_ERR_IO;
            return state->error;
        }
        for (i = 0; i < ret && i < FS_BROWSER_MAX_ENTRIES; ++i) {
            fs_dir_entry_t *dst = &state->entries[state->count];
            if (entries[i].filename[0] == '\0') continue;
            if (strcmp(entries[i].filename, ".") == 0 ||
                strcmp(entries[i].filename, "..") == 0) continue;
            memset(dst, 0, sizeof(*dst));
            strncpy(dst->name, entries[i].filename, sizeof(dst->name) - 1);
            dst->kind = (entries[i].fileProperties & FILEXIO_DIRFLAGS_DIR)
                ? FS_ENTRY_DIR : FS_ENTRY_FILE;
            dst->size_bytes = entries[i].fileSize;
            state->count++;
        }
        if (state->selected >= state->count) {
            state->selected = state->count > 0 ? state->count - 1 : 0;
        }
        state->error = PS2TEST_HDD_ERR_NONE;
        return state->error;
    }
#else
    return PS2TEST_HDD_ERR_UNSUPPORTED;
#endif
}

void fs_browser_move_up(fs_browser_state_t *state)
{
    if (state != NULL && state->selected > 0) state->selected--;
}

void fs_browser_move_down(fs_browser_state_t *state)
{
    if (state == NULL || state->count <= 0) return;
    if (state->selected < state->count - 1) state->selected++;
}

const fs_dir_entry_t *fs_browser_selected(const fs_browser_state_t *state)
{
    if (state == NULL || state->selected < 0 || state->selected >= state->count) {
        return NULL;
    }
    return &state->entries[state->selected];
}

ps2test_hdd_error_t fs_browser_enter(fs_browser_state_t *state)
{
    const fs_dir_entry_t *entry;
    char prev_path[FS_BROWSER_PATH_MAX];
    int32_t prev_selected;
    ps2test_hdd_error_t err;
    if (state == NULL) return PS2TEST_HDD_ERR_INVALID_ARG;
    if (!state->mounted) return PS2TEST_HDD_ERR_NOT_INIT;
    entry = fs_browser_selected(state);
    if (entry == NULL || entry->kind != FS_ENTRY_DIR) {
        return PS2TEST_HDD_ERR_INVALID_ARG;
    }
    copy_str(prev_path, sizeof(prev_path), state->path);
    prev_selected = state->selected;
    path_join(state->path, sizeof(state->path), prev_path, entry->name);
    state->selected = 0;
    err = fs_browser_refresh(state);
    if (err != PS2TEST_HDD_ERR_NONE) {
        copy_str(state->path, sizeof(state->path), prev_path);
        state->selected = prev_selected;
    }
    return err;
}

ps2test_hdd_error_t fs_browser_back(fs_browser_state_t *state)
{
    char prev_path[FS_BROWSER_PATH_MAX];
    int32_t prev_selected;
    size_t len;
    char *p;
    ps2test_hdd_error_t err;
    if (state == NULL) return PS2TEST_HDD_ERR_INVALID_ARG;
    if (!state->mounted) return PS2TEST_HDD_ERR_NOT_INIT;
    copy_str(prev_path, sizeof(prev_path), state->path);
    prev_selected = state->selected;
    len = strlen(state->path);
    if (len <= 1) {
        copy_str(state->path, sizeof(state->path), "/");
    } else {
        while (len > 1 && state->path[len - 1] == '/') {
            state->path[--len] = '\0';
        }
        p = strrchr(state->path, '/');
        if (p == NULL || p == state->path) copy_str(state->path, sizeof(state->path), "/");
        else *(p + 1) = '\0';
    }
    state->selected = 0;
    err = fs_browser_refresh(state);
    if (err != PS2TEST_HDD_ERR_NONE) {
        copy_str(state->path, sizeof(state->path), prev_path);
        state->selected = prev_selected;
    }
    return err;
}

void fs_hex_viewer_init(fs_hex_viewer_t *viewer)
{
    if (viewer == NULL) return;
    memset(viewer, 0, sizeof(*viewer));
    viewer->fd = -1;
    viewer->error = PS2TEST_HDD_ERR_NOT_INIT;
}

ps2test_hdd_error_t fs_hex_viewer_open(fs_hex_viewer_t *viewer,
                                       const fs_browser_state_t *browser,
                                       const char *name)
{
    if (viewer == NULL || browser == NULL || name == NULL || !browser->mounted) {
        return PS2TEST_HDD_ERR_INVALID_ARG;
    }

#ifdef __PS2__
    {
        char rel[FS_BROWSER_PATH_MAX];
        char full[FS_BROWSER_PATH_MAX];
        int fd;
        iox_stat_t st;
        memset(&st, 0, sizeof(st));
        path_join(rel, sizeof(rel), browser->path, name);
        snprintf(full, sizeof(full), "%s%s", browser->mountpoint, rel);
        fd = fileXioOpen(full, O_RDONLY, 0);
        if (fd < 0) {
            viewer->error = PS2TEST_HDD_ERR_IO;
            return viewer->error;
        }
        viewer->fd = fd;
        viewer->open = 1;
        viewer->offset = 0;
        viewer->size = (fileXioGetStat(full, &st) >= 0) ? (int32_t)st.size : -1;
        viewer->error = PS2TEST_HDD_ERR_NONE;
        return viewer->error;
    }
#else
    (void)viewer;
    (void)name;
    return PS2TEST_HDD_ERR_UNSUPPORTED;
#endif
}

void fs_hex_viewer_close(fs_hex_viewer_t *viewer)
{
    if (viewer == NULL || !viewer->open) return;
#ifdef __PS2__
    fileXioClose(viewer->fd);
#endif
    viewer->fd = -1;
    viewer->open = 0;
}

ps2test_hdd_error_t fs_hex_viewer_read_lines(fs_hex_viewer_t *viewer,
                                             fs_hex_line_t *lines,
                                             int32_t line_count,
                                             int32_t *out_count)
{
    if (out_count != NULL) *out_count = 0;
    if (viewer == NULL || lines == NULL || !viewer->open || line_count <= 0) {
        return PS2TEST_HDD_ERR_INVALID_ARG;
    }

#ifdef __PS2__
    {
        int32_t produced = 0;
        int32_t i;
        for (i = 0; i < line_count; ++i) {
            uint8_t buf[FS_BROWSER_HEX_BYTES];
            int n = fileXioRead(viewer->fd, buf, (int)sizeof(buf));
            if (n <= 0) break;
            if (n > FS_BROWSER_HEX_BYTES) n = FS_BROWSER_HEX_BYTES;
            memset(&lines[i], 0, sizeof(lines[i]));
            lines[i].offset = (uint32_t)viewer->offset;
            memcpy(lines[i].bytes, buf, (size_t)n);
            lines[i].count = (uint8_t)n;
            viewer->offset += n;
            produced++;
            if (n < FS_BROWSER_HEX_BYTES) break;
        }
        if (out_count != NULL) *out_count = produced;
        return PS2TEST_HDD_ERR_NONE;
    }
#else
    (void)viewer;
    (void)lines;
    (void)line_count;
    return PS2TEST_HDD_ERR_UNSUPPORTED;
#endif
}

void fs_hex_viewer_format_line(const fs_hex_line_t *line, char *dst, int32_t dst_size)
{
    char tmp[80];
    int k;
    int pos;
    int cnt;
    if (dst == NULL || dst_size <= 0) return;
    dst[0] = '\0';
    if (line == NULL) return;
    cnt = (int)line->count;
    if (cnt < 0) cnt = 0;
    if (cnt > FS_BROWSER_HEX_BYTES) cnt = FS_BROWSER_HEX_BYTES;

    pos = snprintf(tmp, sizeof(tmp), "%08X:", (unsigned int)line->offset);
    if (pos < 0 || pos >= (int)sizeof(tmp)) return;
    for (k = 0; k < FS_BROWSER_HEX_BYTES && pos + 3 < (int)sizeof(tmp); ++k) {
        int w;
        if (k < cnt) {
            w = snprintf(tmp + pos, sizeof(tmp) - (size_t)pos, " %02X", (unsigned int)line->bytes[k]);
        } else {
            w = snprintf(tmp + pos, sizeof(tmp) - (size_t)pos, "   ");
        }
        if (w < 0) break;
        pos += w;
    }
    if (pos + 2 < (int)sizeof(tmp)) {
        tmp[pos++] = ' ';
        tmp[pos++] = '|';
    }
    for (k = 0; k < cnt && pos + 1 < (int)sizeof(tmp); ++k) {
        unsigned char ch = line->bytes[k];
        if (ch < 32u || ch > 126u) ch = '.';
        tmp[pos++] = (char)ch;
    }
    if (pos + 1 < (int)sizeof(tmp)) {
        tmp[pos++] = '|';
    }
    tmp[pos] = '\0';
    copy_str(dst, (size_t)dst_size, tmp);
}
