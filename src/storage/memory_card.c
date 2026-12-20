#include "memory_card.h"

#include <stdint.h>
#include <string.h>

#ifdef __PS2__
#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <libmc.h>
#endif

#ifndef MC_TYPE_MC
#define MC_TYPE_MC 0
#endif

static int s_mc_inited = 0;

#ifdef __PS2__
static int mc_load_module(const char* path, int arg_len, const char* args)
{
    int ret = SifLoadModule(path, arg_len, args);
    return ret;
}

/* Wait for an async libmc command to complete.
 * mcSync(1,...) polls (non-blocking) in PS2SDK; 0 means busy, 1 means finished,
 * -1 means not running/unused. We poll with a bounded spin to avoid hanging. */
static mc_error_t mc_wait_sync(int *out_cmd_result)
{
    int state;
    int cmd = 0;
    int result = 0;
    int spins = 0;
    const int kMaxSpins = 2000000; /* bounded wait; prevents hard lock on bad device */

    while (spins < kMaxSpins) {
        state = mcSync(MC_NOWAIT, &cmd, &result);
        if (state == 0) {
            spins++;
            continue;
        }
        if (state == 1) {
            /* mcSync result is command-specific. For mcGetInfo, -1 and -2 mean
             * formatted/unformatted card inserted; only callers interpret it. */
            if (out_cmd_result) {
                *out_cmd_result = result;
            }
            return MC_ERR_NONE;
        }
        if (state == -1) {
            /* No command pending/ready; treat as I/O error for the caller. */
            return MC_ERR_IO;
        }
        /* Unknown state */
        return MC_ERR_IO;
    }

    return MC_ERR_TIMEOUT;
}
#endif

mc_error_t mc_diag_init(void)
{
#ifdef __PS2__
    int ret;

    SifInitRpc(0);

    /* Load required I/O modules for memory card access (best-effort sequence).
     * These may already be resident depending on boot environment. */
    (void)mc_load_module("rom0:SIO2MAN", 0, NULL);
    (void)mc_load_module("rom0:MCMAN", 0, NULL);
    (void)mc_load_module("rom0:MCSERV", 0, NULL);

    ret = mcInit(MC_TYPE_MC);
    if (ret < 0) {
        s_mc_inited = 0;
        return MC_ERR_IO;
    }

    s_mc_inited = 1;
    return MC_ERR_NONE;
#else
    s_mc_inited = 0;
    return MC_ERR_NOT_INIT;
#endif
}

void mc_diag_shutdown(void)
{
#ifdef __PS2__
    /* libmc does not require explicit global shutdown in typical usage; keep state clear. */
    s_mc_inited = 0;
#else
    s_mc_inited = 0;
#endif
}

#ifdef __PS2__
static mc_status_t status_from_info(int type, int formatted)
{
    /* mcGetInfo reports: <= 0 no card (sceMcTypeNoCard == 0), 1 PS1 card,
     * 2 PS2 card, 3 PocketStation. MC_TYPE_MC (0) is only for mcInit(). */
    if (type <= 0) {
        return MC_STATUS_NOT_PRESENT;
    }
    if (formatted == 0) {
        return MC_STATUS_UNFORMATTED;
    }
    if (type == 2) {
        return MC_STATUS_READY;
    }
    return MC_STATUS_UNSUPPORTED;
}

static void fill_error_from_status(mc_card_info_t *out_info)
{
    switch (out_info->status) {
        case MC_STATUS_NOT_PRESENT:
            out_info->last_error = MC_ERR_NO_CARD;
            break;
        case MC_STATUS_UNFORMATTED:
            out_info->last_error = MC_ERR_UNFORMATTED;
            break;
        case MC_STATUS_UNSUPPORTED:
            out_info->last_error = MC_ERR_UNSUPPORTED;
            break;
        case MC_STATUS_READY:
            out_info->last_error = MC_ERR_NONE;
            break;
        default:
            out_info->last_error = MC_ERR_IO;
            break;
    }
}
#endif

mc_error_t mc_diag_query_slot(mc_slot_t slot, mc_card_info_t* out_info)
{
    if (out_info == NULL) {
        return MC_ERR_INVALID_ARG;
    }
    memset(out_info, 0, sizeof(*out_info));
    out_info->slot = slot;
    out_info->status = MC_STATUS_UNKNOWN;
    out_info->last_error = MC_ERR_NONE;
    out_info->type = -1;
    out_info->formatted = 0;
    out_info->free_kb = -1;
    out_info->bad_block = -1;

    if (slot != MC_SLOT_PORT0 && slot != MC_SLOT_PORT1) {
        out_info->status = MC_STATUS_ERROR;
        out_info->last_error = MC_ERR_INVALID_ARG;
        return MC_ERR_INVALID_ARG;
    }

#ifdef __PS2__
    if (!s_mc_inited) {
        out_info->status = MC_STATUS_ERROR;
        out_info->last_error = MC_ERR_NOT_INIT;
        return MC_ERR_NOT_INIT;
    }

    {
        int port = (slot == MC_SLOT_PORT0) ? 0 : 1;
        int slot_idx = 0; /* main slot only; read-only detection */
        int type = -1;
        int formatted = 0;
        int free_clusters = 0;
        int ret;
        int cmd_ret = 0;
        mc_error_t sync_err;

        ret = mcGetInfo(port, slot_idx, &type, &formatted, &free_clusters);
        if (ret < 0) {
            out_info->status = MC_STATUS_ERROR;
            out_info->last_error = MC_ERR_IO;
            return MC_ERR_IO;
        }

        /* mcGetInfo is asynchronous: poll mcSync until completion or timeout. */
        sync_err = mc_wait_sync(&cmd_ret);
        if (sync_err != MC_ERR_NONE) {
            out_info->type = type;
            out_info->formatted = formatted;
            out_info->status = (sync_err == MC_ERR_TIMEOUT) ? MC_STATUS_ERROR : MC_STATUS_ERROR;
            out_info->last_error = sync_err;
            return sync_err;
        }

        /* mcGetInfo result: 0 = same card, -1 = formatted card inserted,
         * -2 = unformatted card inserted, < -2 = hardware error. */
        if (cmd_ret < -2) {
            out_info->type = type;
            out_info->formatted = formatted;
            out_info->status = MC_STATUS_ERROR;
            out_info->last_error = MC_ERR_IO;
            return MC_ERR_IO;
        }
        if (cmd_ret == -1) formatted = 1;
        if (cmd_ret == -2) formatted = 0;

        out_info->type = type;
        out_info->formatted = formatted;
        out_info->status = status_from_info(type, formatted);

        if (out_info->status == MC_STATUS_READY && free_clusters >= 0) {
            /* Common PS2 MC cluster size is 8KB; libmc reports free clusters.
             * Guard against signed 32-bit overflow when multiplying by 8. */
            if (free_clusters > (INT32_MAX / 8)) {
                out_info->free_kb = INT32_MAX;
            } else {
                out_info->free_kb = free_clusters * 8;
            }
        }

        fill_error_from_status(out_info);
        return out_info->last_error;
    }
#else
    out_info->status = MC_STATUS_NOT_PRESENT;
    out_info->last_error = MC_ERR_NOT_INIT;
    return MC_ERR_NOT_INIT;
#endif
}

mc_error_t mc_diag_query_all(mc_card_info_t out_info[MC_SLOT_COUNT])
{
    mc_error_t err0;
    mc_error_t err1;
    if (out_info == NULL) {
        return MC_ERR_INVALID_ARG;
    }
    err0 = mc_diag_query_slot(MC_SLOT_PORT0, &out_info[MC_SLOT_PORT0]);
    err1 = mc_diag_query_slot(MC_SLOT_PORT1, &out_info[MC_SLOT_PORT1]);
    if (err0 != MC_ERR_NONE && err0 != MC_ERR_NO_CARD && err0 != MC_ERR_UNFORMATTED && err0 != MC_ERR_UNSUPPORTED) {
        return err0;
    }
    if (err1 != MC_ERR_NONE && err1 != MC_ERR_NO_CARD && err1 != MC_ERR_UNFORMATTED && err1 != MC_ERR_UNSUPPORTED) {
        return err1;
    }
    return MC_ERR_NONE;
}

const char* mc_status_to_cstr(mc_status_t status)
{
    switch (status) {
        case MC_STATUS_UNKNOWN: return "unknown";
        case MC_STATUS_NOT_PRESENT: return "not_present";
        case MC_STATUS_UNFORMATTED: return "unformatted";
        case MC_STATUS_UNSUPPORTED: return "unsupported";
        case MC_STATUS_READY: return "ready";
        case MC_STATUS_ERROR: return "error";
        default: return "unknown";
    }
}

const char* mc_error_to_cstr(mc_error_t err)
{
    switch (err) {
        case MC_ERR_NONE: return "none";
        case MC_ERR_NOT_INIT: return "not_init";
        case MC_ERR_NO_CARD: return "no_card";
        case MC_ERR_UNFORMATTED: return "unformatted";
        case MC_ERR_UNSUPPORTED: return "unsupported";
        case MC_ERR_IO: return "io_error";
        case MC_ERR_TIMEOUT: return "timeout";
        case MC_ERR_INVALID_ARG: return "invalid_arg";
        default: return "unknown";
    }
}
