#include "memory_card_browser.h"

#include <stdio.h>
#include <string.h>

#ifdef __PS2__
#include <libmc.h>
#include <kernel.h>
#endif

#define MC_BROWSER_FLAG_SUBDIR 0x0020

static void path_join(char* dst, size_t dstsz, const char* base, const char* name)
{
    size_t blen;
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
    if (strcmp(base, "/") == 0) {
        snprintf(dst, dstsz, "/%s", name);
    } else {
        snprintf(dst, dstsz, "%s/%s", base, name);
    }
    blen = strlen(dst);
    (void)blen;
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
        mcTable table[MC_BROWSER_MAX_ENTRIES];
        int i;

        memset(table, 0, sizeof(table));

        /* Request directory listing. Read-only. */
        ret = mcGetDir(port, slot_idx, state->current_path, 0, MC_BROWSER_MAX_ENTRIES, table);
        if (ret < 0) {
            state->last_error = MC_ERR_IO;
            return MC_ERR_IO;
        }
        if (mcSync(0, NULL, &cmd_ret) < 0 || cmd_ret < 0) {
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
            const mcTable* src = &table[i];

            if (src->name[0] == '\0') {
                continue;
            }
            if (is_dot_entry(src->name)) {
                continue;
            }

            memset(dst, 0, sizeof(*dst));
            strncpy(dst->name, src->name, MC_BROWSER_NAME_MAX - 1);
            dst->name[MC_BROWSER_NAME_MAX - 1] = '\0';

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

    path_join(new_path, sizeof(new_path), state->current_path, ent->name);
    strncpy(state->current_path, new_path, sizeof(state->current_path) - 1);
    state->current_path[sizeof(state->current_path) - 1] = '\0';
    state->selected_index = 0;
    state->scroll_offset = 0;
    return mc_browser_refresh(state);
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
        strncpy(state->current_path, "/", sizeof(state->current_path) - 1);
        state->current_path[sizeof(state->current_path) - 1] = '\0';
        state->selected_index = 0;
        return mc_browser_refresh(state);
    }
    /* strip trailing slash if any */
    if (state->current_path[len - 1] == '/') {
        state->current_path[len - 1] = '\0';
    }
    p = strrchr(state->current_path, '/');
    if (p == NULL || p == state->current_path) {
        strncpy(state->current_path, "/", sizeof(state->current_path) - 1);
    } else {
        *(p + 1) = '\0';
        if (strcmp(state->current_path, "") == 0) {
            strncpy(state->current_path, "/", sizeof(state->current_path) - 1);
        }
    }
    state->current_path[sizeof(state->current_path) - 1] = '\0';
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
        if (mcSync(0, NULL, &cmd_ret) < 0 || cmd_ret < 0) {
            return MC_ERR_IO;
        }
        fd = cmd_ret;

        ret = mcRead(fd, buf, (int)sizeof(buf));
        if (ret < 0) {
            (void)mcClose(fd);
            (void)mcSync(0, NULL, &cmd_ret);
            return MC_ERR_IO;
        }
        if (mcSync(0, NULL, &cmd_ret) < 0 || cmd_ret < 0) {
            (void)mcClose(fd);
            (void)mcSync(0, NULL, &cmd_ret);
            return MC_ERR_IO;
        }
        nread = cmd_ret;

        ret = mcClose(fd);
        (void)ret;
        (void)mcSync(0, NULL, &cmd_ret);

        if (nread < 0x40) {
            return MC_ERR_IO;
        }

        out_info->present = 1;
        out_info->flags = (uint16_t)(buf[0x00] | ((uint16_t)buf[0x01] << 8));
        memcpy(out_info->title, &buf[0x0C], 31);
        out_info->title[31] = '\0';
        memcpy(out_info->title2, &buf[0x2C], 31);
        out_info->title2[31] = '\0';
        if ((size_t)nread > 0x8C) {
            memcpy(out_info->icon_name, &buf[0x6C], 31);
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
