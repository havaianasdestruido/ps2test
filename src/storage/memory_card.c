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
#define MC_TYPE_MC 2
#endif

static int s_mc_inited = 0;

#ifdef __PS2__
static int mc_load_module(const char* path, int arg_len, const char* args)
{
    int ret = SifLoadModule(path, arg_len, args);
    return ret;
}
#endif

mc_error_t mc_diag_init(void)
{
#ifdef __PS2__
    int ret;

    SifInitRpc(0);

    /* Load required I/O/modules for memory card access (best-effort sequence). */
    ret = mc_load_module("rom0:SIO2MAN", 0, NULL);
    if (ret < 0) {
        /* Try alternate common paths if ROM path fails (loaded elsewhere). */
    }
    ret = mc_load_module("rom0:MCMAN", 0, NULL);
    if (ret < 0) {
        /* ignore, may already be loaded */
    }
    ret = mc_load_module("rom0:MCSERV", 0, NULL);
    if (ret < 0) {
        /* ignore, may already be loaded */
    }

    mcInit(MC_TYPE_MC);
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
    if (type < 0) {
        return MC_STATUS_NOT_PRESENT;
    }
    if (formatted == 0) {
        return MC_STATUS_UNFORMATTED;
    }
    /* type == 2 is standard PS2 MC in common cases; treat others as unsupported/unknown but present. */
    if (type == MC_TYPE_MC || type == 0x2) {
        return MC_STATUS_READY;
    }
    return MC_STATUS_UNSUPPORTED;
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
        int slot_idx = 0; /* main slot */
        int type = 0;
        int formatted = 0;
        int free_clusters = 0;
        int ret;

        ret = mcGetInfo(port, slot_idx, &type, &formatted, &free_clusters);
        if (ret == 0) {
            /* wait for completion */
            int cmd_ret = 0;
            int res = mcSync(0, NULL, &cmd_ret);
            (void)res;
            if (cmd_ret < 0) {
                out_info->status = MC_STATUS_ERROR;
                out_info->last_error = MC_ERR_IO;
                out_info->type = type;
                out_info->formatted = formatted;
                return MC_ERR_IO;
            }
        } else {
            out_info->status = MC_STATUS_ERROR;
            out_info->last_error = MC_ERR_IO;
            return MC_ERR_IO;
        }

        out_info->type = type;
        out_info->formatted = formatted;
        out_info->status = status_from_info(type, formatted);

        if (out_info->status == MC_STATUS_READY && free_clusters >= 0) {
            /* PS2 MC cluster size is commonly 8KB; mcGetInfo free is often in clusters depending on impl.
               We report as KB conservatively: free_clusters * 8 (common). */
            out_info->free_kb = free_clusters * 8;
        } else if (out_info->status == MC_STATUS_READY) {
            out_info->free_kb = -1;
        }

        if (out_info->status == MC_STATUS_NOT_PRESENT) {
            out_info->last_error = MC_ERR_NO_CARD;
        } else if (out_info->status == MC_STATUS_UNFORMATTED) {
            out_info->last_error = MC_ERR_UNFORMATTED;
        } else if (out_info->status == MC_STATUS_UNSUPPORTED) {
            out_info->last_error = MC_ERR_UNSUPPORTED;
        } else if (out_info->status == MC_STATUS_READY) {
            out_info->last_error = MC_ERR_NONE;
        } else {
            out_info->last_error = MC_ERR_IO;
        }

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
