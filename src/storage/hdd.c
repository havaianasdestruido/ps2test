#include "hdd.h"

#include <stdio.h>
#include <string.h>

#ifdef __PS2__
#include <libhdd.h>
#endif

static ps2test_hdd_fs_kind_t kind_from_name(const char *name)
{
    if (name == NULL) return PS2TEST_HDD_FS_UNKNOWN;
    if (strstr(name, "PFS") != NULL || strstr(name, "pfs") != NULL) {
        return PS2TEST_HDD_FS_PFS;
    }
    return PS2TEST_HDD_FS_OTHER;
}

const char *ps2test_hdd_status_to_cstr(ps2test_hdd_status_t status)
{
    switch (status) {
        case PS2TEST_HDD_STATUS_ABSENT: return "not present";
        case PS2TEST_HDD_STATUS_UNFORMATTED: return "unformatted";
        case PS2TEST_HDD_STATUS_READY: return "ready";
        case PS2TEST_HDD_STATUS_ERROR: return "error";
        default: return "unknown";
    }
}

const char *ps2test_hdd_error_to_cstr(ps2test_hdd_error_t err)
{
    switch (err) {
        case PS2TEST_HDD_ERR_NONE: return "none";
        case PS2TEST_HDD_ERR_NOT_INIT: return "not initialized";
        case PS2TEST_HDD_ERR_ABSENT: return "no HDD";
        case PS2TEST_HDD_ERR_UNFORMATTED: return "unformatted";
        case PS2TEST_HDD_ERR_UNSUPPORTED: return "unsupported";
        case PS2TEST_HDD_ERR_IO: return "I/O error";
        case PS2TEST_HDD_ERR_INVALID_ARG: return "invalid argument";
        case PS2TEST_HDD_ERR_BUFFER_TOO_SMALL: return "buffer too small";
        default: return "unknown error";
    }
}

const char *ps2test_hdd_fs_kind_to_cstr(ps2test_hdd_fs_kind_t kind)
{
    switch (kind) {
        case PS2TEST_HDD_FS_PFS: return "PFS";
        case PS2TEST_HDD_FS_OTHER: return "other";
        default: return "unknown";
    }
}

int ps2test_hdd_is_absent(const ps2test_hdd_state_t *state)
{
    return state != NULL && state->status == PS2TEST_HDD_STATUS_ABSENT;
}

int ps2test_hdd_can_browse(const ps2test_hdd_state_t *state)
{
    uint8_t i;
    if (state == NULL || state->status != PS2TEST_HDD_STATUS_READY) return 0;
    for (i = 0; i < state->partition_count; ++i) {
        if (state->partitions[i].supported) return 1;
    }
    return 0;
}

ps2test_hdd_error_t ps2test_hdd_diag_init(ps2test_hdd_state_t *state)
{
    if (state == NULL) return PS2TEST_HDD_ERR_INVALID_ARG;
    memset(state, 0, sizeof(*state));
    state->status = PS2TEST_HDD_STATUS_UNKNOWN;
    state->last_error = PS2TEST_HDD_ERR_NONE;
    state->initialized = 1;
    return ps2test_hdd_diag_refresh(state);
}

ps2test_hdd_error_t ps2test_hdd_diag_refresh(ps2test_hdd_state_t *state)
{
    if (state == NULL) return PS2TEST_HDD_ERR_INVALID_ARG;
    if (!state->initialized) return PS2TEST_HDD_ERR_NOT_INIT;

#ifdef __PS2__
    {
        t_hddInfo info;
        t_hddFilesystem fs[PS2TEST_HDD_MAX_FILESYSTEMS];
        int count;
        int i;

        memset(&info, 0, sizeof(info));
        memset(fs, 0, sizeof(fs));

        state->info.present = (uint8_t)(hddCheckPresent() > 0);
        if (!state->info.present) {
            state->status = PS2TEST_HDD_STATUS_ABSENT;
            state->last_error = PS2TEST_HDD_ERR_ABSENT;
            state->filesystem_count = 0;
            state->partition_count = 0;
            return PS2TEST_HDD_ERR_ABSENT;
        }

        state->info.formatted = (uint8_t)(hddCheckFormatted() > 0);
        if (!state->info.formatted) {
            state->status = PS2TEST_HDD_STATUS_UNFORMATTED;
            state->last_error = PS2TEST_HDD_ERR_UNFORMATTED;
            state->filesystem_count = 0;
            state->partition_count = 0;
            return PS2TEST_HDD_ERR_UNFORMATTED;
        }

        hddGetInfo(&info);
        state->info.info_available = 1;
        state->info.total_mb = info.hddSize;
        state->info.free_mb = info.hddFree;
        state->info.max_partition_mb = info.hddMaxPartitionSize;

        count = hddGetFilesystemList(fs, PS2TEST_HDD_MAX_FILESYSTEMS);
        if (count < 0) {
            state->status = PS2TEST_HDD_STATUS_ERROR;
            state->last_error = PS2TEST_HDD_ERR_IO;
            return PS2TEST_HDD_ERR_IO;
        }
        if (count > PS2TEST_HDD_MAX_FILESYSTEMS) count = PS2TEST_HDD_MAX_FILESYSTEMS;

        state->filesystem_count = (uint8_t)count;
        state->partition_count = 0;
        {
            int pfs_idx = 0;
            for (i = 0; i < count; ++i) {
                ps2test_hdd_filesystem_t *dst = &state->filesystems[i];
                memset(dst, 0, sizeof(*dst));
                strncpy(dst->name, fs[i].name, sizeof(dst->name) - 1);
                strncpy(dst->block_device, fs[i].filename, sizeof(dst->block_device) - 1);
                dst->size_mb = fs[i].size;
                dst->free_mb = fs[i].freeSpace;
                dst->file_system_group = fs[i].fileSystemGroup;
                dst->formatted = (uint8_t)(fs[i].formatted ? 1 : 0);
                dst->kind = kind_from_name(fs[i].name);
                dst->supported = (uint8_t)(dst->kind == PS2TEST_HDD_FS_PFS && dst->formatted);

                if (state->partition_count < PS2TEST_HDD_MAX_FILESYSTEMS) {
                    ps2test_hdd_partition_t *p = &state->partitions[state->partition_count];
                    memset(p, 0, sizeof(*p));
                    strncpy(p->name, fs[i].name, sizeof(p->name) - 1);
                    p->kind = dst->kind;
                    p->size_mb = dst->size_mb;
                    p->supported = dst->supported;
                    if (p->supported) {
                        snprintf(p->mountpoint, sizeof(p->mountpoint), "pfs%d:", pfs_idx++);
                    }
                    state->partition_count++;
                }
            }
        }

        state->status = PS2TEST_HDD_STATUS_READY;
        state->last_error = PS2TEST_HDD_ERR_NONE;
        return PS2TEST_HDD_ERR_NONE;
    }
#else
    state->status = PS2TEST_HDD_STATUS_ABSENT;
    state->last_error = PS2TEST_HDD_ERR_ABSENT;
    state->filesystem_count = 0;
    state->partition_count = 0;
    return PS2TEST_HDD_ERR_ABSENT;
#endif
}
