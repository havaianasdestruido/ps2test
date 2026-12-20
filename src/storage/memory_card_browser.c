#include "memory_card_browser.h"

#include <stdio.h>
#include <string.h>

#ifdef __PS2__
#include <libmc.h>
#include <kernel.h>
#endif

#define MC_BROWSER_FLAG_SUBDIR 0x0020
#define MC_BROWSER_FLAG_FILE   0x0010

#ifdef __PS2__
static mc_error_t mc_wait_sync(int *out_cmd_result)
{
    int state;
    int cmd = 0;
    int result = 0;
    int spins = 0;
    const int kMaxSpins = 2000000;

    while (spins < kMaxSpins) {
        state = mcSync(MC_NOWAIT, &cmd, &result);
        if (state == 0) {
            spins++;
            continue;
        }
        if (state == 1) {
            if (out_cmd_result) {
                *out_cmd_result = result;
            }
            return MC_ERR_NONE;
        }
        return MC_ERR_IO;
    }
    return MC_ERR_TIMEOUT;
}
#endif

static void path_join(char* dst, size_t dstsz, const char* base, const char* name)
{
    size_t blen;
    char trimmed[MC_BROWSER_PATH_MAX];
    if (dst == NULL || dstsz == 0) {
        return;
    }
    if (base == NULL || base[0] == '\0') {
        base = "/";
    }
    if (name == NULL || name[0] == '\0') {
        snprintf(dst, dstsz, "%s", base);
        return;
    }
    snprintf(trimmed, sizeof(trimmed), "%s", base);
    blen = strlen(trimmed);
    while (blen > 1 && trimmed[blen - 1] == '/') {
        trimmed[--blen] = '\0';
    }
    if (strcmp(trimmed, "/") == 0) {
        snprintf(dst, dstsz, "/%s", name);
    } else {
        snprintf(dst, dstsz, "%s/%s", trimmed, name);
    }
}

static void copy_str(char* dst, size_t dstsz, const char* src)
{
    if (dst == NULL || dstsz == 0) {
        return;
    }
    if (src == NULL) {
        dst[0] = '\0';
        return;
    }
    snprintf(dst, dstsz, "%s", src);
}

void mc_browser_init(mc_browser_state_t* state, mc_slot_t slot)
{
    if (state == NULL) {
        return;
    }
    memset(state, 0, sizeof(*state));
    state->slot = slot;
    state->current_path[0] = '/';
    state->current_path[1] = '\0';
    state->entry_count = 0;
    state->selected_index = 0;
    state->scroll_offset = 0;
    state->last_error = MC_ERR_NONE;
}

#ifdef __PS2__
static int is_dot_entry(const char* name)
{
    if (name == NULL) {
        return 1;
    }
    if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) {
        return 1;
    }
    return 0;
}
#endif

mc_error_t mc_browser_refresh(mc_browser_state_t* state)
{
    if (state == NULL) {
        return MC_ERR_INVALID_ARG;
    }
    state->entry_count = 0;
    state->last_error = MC_ERR_NONE;

#ifdef __PS2__
    {
        int port = (state->slot == MC_SLOT_PORT0) ? 0 : 1;
        int slot_idx = 0;
        int ret;
        int cmd_ret = 0;
        int entry_count = 0;
        sceMcTblGetDir table[MC_BROWSER_MAX_ENTRIES];
        char pattern[MC_BROWSER_PATH_MAX + 4];
        size_t plen;
        int i;

        memset(table, 0, sizeof(table));
        snprintf(pattern, sizeof(pattern), "%s", state->current_path);
        plen = strlen(pattern);
        if (plen == 0) {
            snprintf(pattern, sizeof(pattern), "/*");
        } else if (pattern[plen - 1] == '/') {
            snprintf(pattern + plen, sizeof(pattern) - plen, "*");
        } else {
            snprintf(pattern + plen, sizeof(pattern) - plen, "/*");
        }

        /* Request directory listing using wildcard pattern. Read-only. */
        ret = mcGetDir(port, slot_idx, pattern, 0, MC_BROWSER_MAX_ENTRIES, table);
        if (ret < 0) {
            state->last_error = MC_ERR_IO;
            return MC_ERR_IO;
        }
        if (mc_wait_sync(&cmd_ret) != MC_ERR_NONE || cmd_ret < 0) {
            state->last_error = MC_ERR_IO;
            return MC_ERR_IO;
        }
        entry_count = cmd_ret;
        if (entry_count < 0) {
            entry_count = 0;
        }
        if (entry_count > MC_BROWSER_MAX_ENTRIES) {
            entry_count = MC_BROWSER_MAX_ENTRIES;
        }

        for (i = 0; i < entry_count; i++) {
            mc_dir_entry_t* dst = &state->entries[state->entry_count];
            const sceMcTblGetDir* src = &table[i];

            if (src->EntryName[0] == '\0') {
                continue;
            }
            if (is_dot_entry((const char *)src->EntryName)) {
                continue;
            }

            memset(dst, 0, sizeof(*dst));
            copy_str(dst->name, sizeof(dst->name), (const char *)src->EntryName);

            /* attrFile: directory bit commonly 0x0020 */
            if ((src->AttrFile & MC_BROWSER_FLAG_SUBDIR) != 0) {
                dst->kind = MC_ENTRY_DIR;
                dst->size_bytes = 0;
            } else {
                dst->kind = MC_ENTRY_FILE;
                dst->size_bytes = (uint32_t)src->FileSizeByte;
            }
            dst->mode = (uint16_t)src->AttrFile;
            dst->has_stat = 1;
            state->entry_count++;
        }

        if (state->selected_index >= state->entry_count) {
            state->selected_index = (state->entry_count > 0) ? (state->entry_count - 1) : 0;
        }
        return MC_ERR_NONE;
    }
#else
    state->last_error = MC_ERR_NOT_INIT;
    return MC_ERR_NOT_INIT;
#endif
}

void mc_browser_move_up(mc_browser_state_t* state)
{
    if (state == NULL) {
        return;
    }
    if (state->selected_index > 0) {
        state->selected_index--;
    }
}

void mc_browser_move_down(mc_browser_state_t* state)
{
    if (state == NULL) {
        return;
    }
    if (state->entry_count > 0 && state->selected_index < (state->entry_count - 1)) {
        state->selected_index++;
    }
}

void mc_browser_page_up(mc_browser_state_t* state, int32_t page_size)
{
    if (state == NULL || page_size <= 0) {
        return;
    }
    state->selected_index -= page_size;
    if (state->selected_index < 0) {
        state->selected_index = 0;
    }
}

void mc_browser_page_down(mc_browser_state_t* state, int32_t page_size)
{
    if (state == NULL || page_size <= 0) {
        return;
    }
    state->selected_index += page_size;
    if (state->entry_count > 0 && state->selected_index >= state->entry_count) {
        state->selected_index = state->entry_count - 1;
    }
    if (state->selected_index < 0) {
        state->selected_index = 0;
    }
}

mc_error_t mc_browser_enter(mc_browser_state_t* state)
{
    const mc_dir_entry_t* ent;
    char new_path[MC_BROWSER_PATH_MAX];
    char prev_path[MC_BROWSER_PATH_MAX];
    int32_t prev_selected;
    int32_t prev_scroll;
    mc_error_t err;

    if (state == NULL) {
        return MC_ERR_INVALID_ARG;
    }
    ent = mc_browser_selected(state);
    if (ent == NULL) {
        return MC_ERR_INVALID_ARG;
    }
    if (ent->kind != MC_ENTRY_DIR) {
        return MC_ERR_INVALID_ARG;
    }

    copy_str(prev_path, sizeof(prev_path), state->current_path);
    prev_selected = state->selected_index;
    prev_scroll = state->scroll_offset;

    path_join(new_path, sizeof(new_path), state->current_path, ent->name);
    copy_str(state->current_path, sizeof(state->current_path), new_path);
    state->selected_index = 0;
    state->scroll_offset = 0;
    err = mc_browser_refresh(state);
    if (err != MC_ERR_NONE) {
        copy_str(state->current_path, sizeof(state->current_path), prev_path);
        state->selected_index = prev_selected;
        state->scroll_offset = prev_scroll;
    }
    return err;
}

mc_error_t mc_browser_back(mc_browser_state_t* state)
{
    size_t len;
    char* p;

    if (state == NULL) {
        return MC_ERR_INVALID_ARG;
    }
    len = strlen(state->current_path);
    if (len <= 1) {
        copy_str(state->current_path, sizeof(state->current_path), "/");
        state->selected_index = 0;
        state->scroll_offset = 0;
        return mc_browser_refresh(state);
    }
    /* strip trailing slash if any */
    while (len > 1 && state->current_path[len - 1] == '/') {
        state->current_path[--len] = '\0';
    }
    p = strrchr(state->current_path, '/');
    if (p == NULL || p == state->current_path) {
        copy_str(state->current_path, sizeof(state->current_path), "/");
    } else {
        *(p + 1) = '\0';
        if (state->current_path[0] == '\0') {
            copy_str(state->current_path, sizeof(state->current_path), "/");
        }
    }
    state->selected_index = 0;
    state->scroll_offset = 0;
    return mc_browser_refresh(state);
}

mc_error_t mc_browser_read_icon_sys(mc_slot_t slot, const char* save_path, mc_icon_sys_info_t* out_info)
{
    if (out_info == NULL || save_path == NULL) {
        return MC_ERR_INVALID_ARG;
    }
    memset(out_info, 0, sizeof(*out_info));
    out_info->present = 0;

#ifdef __PS2__
    {
        char icon_path[MC_BROWSER_PATH_MAX];
        int fd = -1;
        int ret;
        int cmd_ret = 0;
        uint8_t buf[512];
        int nread = 0;
        int port = (slot == MC_SLOT_PORT0) ? 0 : 1;

        if (save_path[0] == '/' && save_path[1] == '\0') {
            return MC_ERR_INVALID_ARG;
        }
        if (save_path[strlen(save_path) - 1] == '/') {
            snprintf(icon_path, sizeof(icon_path), "%sicon.sys", save_path);
        } else {
            snprintf(icon_path, sizeof(icon_path), "%s/icon.sys", save_path);
        }

        /* Open read-only (mode 1 is commonly read in libmc). */
        ret = mcOpen(port, 0, icon_path, 1);
        if (ret < 0) {
            return MC_ERR_IO;
        }
        if (mc_wait_sync(&cmd_ret) != MC_ERR_NONE || cmd_ret < 0) {
            return MC_ERR_IO;
        }
        fd = cmd_ret;

        ret = mcRead(fd, buf, (int)sizeof(buf));
        if (ret < 0) {
            (void)mcClose(fd);
            (void)mc_wait_sync(&cmd_ret);
            return MC_ERR_IO;
        }
        if (mc_wait_sync(&cmd_ret) != MC_ERR_NONE || cmd_ret < 0) {
            (void)mcClose(fd);
            (void)mc_wait_sync(&cmd_ret);
            return MC_ERR_IO;
        }
        nread = cmd_ret;

        ret = mcClose(fd);
        (void)ret;
        (void)mc_wait_sync(&cmd_ret);

        if (nread < 0x104) {
            return MC_ERR_UNSUPPORTED;
        }

        /* Validate PS2 icon.sys magic header ("PS2D"). */
        if (buf[0] != 'P' || buf[1] != 'S' || buf[2] != '2' || buf[3] != 'D') {
            return MC_ERR_UNSUPPORTED;
        }

        out_info->present = 1;
        out_info->flags = (uint16_t)(buf[0x04] | ((uint16_t)buf[0x05] << 8));
        {
            uint16_t line2_off = (uint16_t)(buf[0x06] | ((uint16_t)buf[0x07] << 8));
            size_t title_len = 0x44u; /* 68 bytes at 0xC0..0x103 */
            if (line2_off > 0u && line2_off < title_len) {
                size_t l1 = (line2_off < 31u) ? (size_t)line2_off : 31u;
                size_t l2_avail = title_len - (size_t)line2_off;
                size_t l2 = (l2_avail < 31u) ? l2_avail : 31u;
                memcpy(out_info->title, &buf[0xC0], l1);
                out_info->title[l1] = '\0';
                memcpy(out_info->title2, &buf[0xC0 + line2_off], l2);
                out_info->title2[l2] = '\0';
            } else {
                memcpy(out_info->title, &buf[0xC0], 31);
                out_info->title[31] = '\0';
                out_info->title2[0] = '\0';
            }
        }
        if ((size_t)nread >= 0x144u) {
            memcpy(out_info->icon_name, &buf[0x104], 31);
            out_info->icon_name[31] = '\0';
        } else {
            out_info->icon_name[0] = '\0';
        }
        return MC_ERR_NONE;
    }
#else
    (void)slot;
    (void)save_path;
    return MC_ERR_NOT_INIT;
#endif
}

const mc_dir_entry_t* mc_browser_selected(const mc_browser_state_t* state)
{
    if (state == NULL) {
        return NULL;
    }
    if (state->entry_count <= 0) {
        return NULL;
    }
    if (state->selected_index < 0 || state->selected_index >= state->entry_count) {
        return NULL;
    }
    return &state->entries[state->selected_index];
}
