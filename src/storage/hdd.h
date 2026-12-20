#ifndef PS2TEST_STORAGE_HDD_H
#define PS2TEST_STORAGE_HDD_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PS2TEST_HDD_FS_NAME_MAX 32
#define PS2TEST_HDD_FS_FILE_MAX 40
#define PS2TEST_HDD_MAX_FILESYSTEMS 16
#define PS2TEST_HDD_PARTITION_NAME_MAX 64
#define PS2TEST_HDD_MOUNTPOINT_MAX 64

typedef enum {
    PS2TEST_HDD_STATUS_UNKNOWN = 0,
    PS2TEST_HDD_STATUS_ABSENT,
    PS2TEST_HDD_STATUS_UNFORMATTED,
    PS2TEST_HDD_STATUS_READY,
    PS2TEST_HDD_STATUS_ERROR
} ps2test_hdd_status_t;

typedef enum {
    PS2TEST_HDD_ERR_NONE = 0,
    PS2TEST_HDD_ERR_NOT_INIT,
    PS2TEST_HDD_ERR_ABSENT,
    PS2TEST_HDD_ERR_UNFORMATTED,
    PS2TEST_HDD_ERR_UNSUPPORTED,
    PS2TEST_HDD_ERR_IO,
    PS2TEST_HDD_ERR_INVALID_ARG,
    PS2TEST_HDD_ERR_BUFFER_TOO_SMALL
} ps2test_hdd_error_t;

typedef struct {
    uint8_t present;
    uint8_t formatted;
    uint8_t info_available;
    uint32_t total_mb;
    uint32_t free_mb;
    uint32_t max_partition_mb;
} ps2test_hdd_info_t;

typedef enum {
    PS2TEST_HDD_FS_UNKNOWN = 0,
    PS2TEST_HDD_FS_PFS,
    PS2TEST_HDD_FS_OTHER
} ps2test_hdd_fs_kind_t;

typedef struct {
    char name[PS2TEST_HDD_FS_NAME_MAX];
    char block_device[PS2TEST_HDD_FS_FILE_MAX];
    ps2test_hdd_fs_kind_t kind;
    uint32_t size_mb;
    uint32_t free_mb;
    int file_system_group;
    uint8_t formatted;
    uint8_t supported;
} ps2test_hdd_filesystem_t;

typedef struct {
    char name[PS2TEST_HDD_PARTITION_NAME_MAX];
    char mountpoint[PS2TEST_HDD_MOUNTPOINT_MAX];
    ps2test_hdd_fs_kind_t kind;
    uint32_t size_mb;
    uint8_t supported;
} ps2test_hdd_partition_t;

typedef struct {
    ps2test_hdd_status_t status;
    ps2test_hdd_error_t last_error;
    ps2test_hdd_info_t info;
    ps2test_hdd_filesystem_t filesystems[PS2TEST_HDD_MAX_FILESYSTEMS];
    uint8_t filesystem_count;
    ps2test_hdd_partition_t partitions[PS2TEST_HDD_MAX_FILESYSTEMS];
    uint8_t partition_count;
    uint8_t initialized;
} ps2test_hdd_state_t;

ps2test_hdd_error_t ps2test_hdd_diag_init(ps2test_hdd_state_t *state);
ps2test_hdd_error_t ps2test_hdd_diag_refresh(ps2test_hdd_state_t *state);
const char *ps2test_hdd_status_to_cstr(ps2test_hdd_status_t status);
const char *ps2test_hdd_error_to_cstr(ps2test_hdd_error_t err);
const char *ps2test_hdd_fs_kind_to_cstr(ps2test_hdd_fs_kind_t kind);
int ps2test_hdd_is_absent(const ps2test_hdd_state_t *state);
int ps2test_hdd_can_browse(const ps2test_hdd_state_t *state);

#ifdef __cplusplus
}
#endif

#endif
