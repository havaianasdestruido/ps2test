#ifndef PS2TEST_STORAGE_MEMORY_CARD_H
#define PS2TEST_STORAGE_MEMORY_CARD_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    MC_SLOT_PORT0 = 0,
    MC_SLOT_PORT1 = 1,
    MC_SLOT_COUNT = 2
} mc_slot_t;

typedef enum {
    MC_STATUS_UNKNOWN = 0,
    MC_STATUS_NOT_PRESENT,
    MC_STATUS_UNFORMATTED,
    MC_STATUS_UNSUPPORTED,
    MC_STATUS_READY,
    MC_STATUS_ERROR
} mc_status_t;

typedef enum {
    MC_ERR_NONE = 0,
    MC_ERR_NOT_INIT,
    MC_ERR_NO_CARD,
    MC_ERR_UNFORMATTED,
    MC_ERR_UNSUPPORTED,
    MC_ERR_IO,
    MC_ERR_TIMEOUT,
    MC_ERR_INVALID_ARG
} mc_error_t;

typedef struct {
    mc_slot_t slot;
    mc_status_t status;
    mc_error_t last_error;
    int32_t type;        /* raw mcGetInfo type */
    int32_t formatted;   /* raw mcGetInfo formatted flag */
    int32_t free_kb;     /* free space in KB if available */
    int32_t bad_block;   /* raw bad block indicator if available */
} mc_card_info_t;

/* Initialize PS2 I/O prerequisites and libmc (read-only usage).
 * Loads required modules (sio2man/mcman/mcserv) when available and calls mcInit.
 * Returns MC_ERR_NONE on success. */
mc_error_t mc_diag_init(void);

/* Shutdown/cleanup libmc state (does not write to cards). */
void mc_diag_shutdown(void);

/* Query a specific slot (0 or 1). Performs mcGetInfo + mcSync (read-only). */
mc_error_t mc_diag_query_slot(mc_slot_t slot, mc_card_info_t* out_info);

/* Convenience: query both slots. */
mc_error_t mc_diag_query_all(mc_card_info_t out_info[MC_SLOT_COUNT]);

/* Human-readable status/error helpers (no localized UI strings here; IDs mapped by caller). */
const char* mc_status_to_cstr(mc_status_t status);
const char* mc_error_to_cstr(mc_error_t err);

#ifdef __cplusplus
}
#endif

#endif /* PS2TEST_STORAGE_MEMORY_CARD_H */
