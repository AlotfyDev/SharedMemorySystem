#ifndef SHM_LOG_RECORD_CONTRACT_H
#define SHM_LOG_RECORD_CONTRACT_H

#include <stdint.h>

typedef enum shm_log_category_e
{
    SHM_LOG_CATEGORY_LIFECYCLE = 1,
    SHM_LOG_CATEGORY_ALLOCATION = 2,
    SHM_LOG_CATEGORY_MEMBERSHIP = 3,
    SHM_LOG_CATEGORY_READINESS = 4,
    SHM_LOG_CATEGORY_FILE_BACKING = 5,
    SHM_LOG_CATEGORY_QUERY = 6,
    SHM_LOG_CATEGORY_ADMINISTRATIVE = 7,
    SHM_LOG_CATEGORY_MANAGERIAL = 8,
    SHM_LOG_CATEGORY_COMPOSED = 9,
    SHM_LOG_CATEGORY_INTEROP = 10
} shm_log_category;

typedef enum shm_log_event_code_e
{
    SHM_LOG_EVENT_MAPPER_CREATED = 1,
    SHM_LOG_EVENT_MAPPER_OPENED = 2,
    SHM_LOG_EVENT_MAPPER_OPEN_FAILED = 3,
    SHM_LOG_EVENT_MAPPER_CLOSED = 4,
    SHM_LOG_EVENT_SEGMENTOR_CREATED = 5,
    SHM_LOG_EVENT_PACKAGE_CREATED = 6,
    SHM_LOG_EVENT_SEGMENT_ALLOCATION_SUCCEEDED = 7,
    SHM_LOG_EVENT_SEGMENT_ALLOCATION_FAILED_INSUFFICIENT_SPACE = 8,
    SHM_LOG_EVENT_SEGMENT_ATTACH_SUCCEEDED = 9,
    SHM_LOG_EVENT_SEGMENT_ATTACH_FAILED_DUPLICATE_MEMBERSHIP = 10,
    SHM_LOG_EVENT_SEGMENT_DETACH_SUCCEEDED = 11,
    SHM_LOG_EVENT_SEGMENT_DETACH_FAILED_NOT_FOUND = 12,
    SHM_LOG_EVENT_FILE_BACKING_OPEN_SUCCEEDED = 13,
    SHM_LOG_EVENT_FILE_BACKING_OPEN_FAILED = 14,
    SHM_LOG_EVENT_FILE_BACKING_FLUSH_SUCCEEDED = 15,
    SHM_LOG_EVENT_FILE_BACKING_FLUSH_FAILED = 16,
    SHM_LOG_EVENT_READINESS_BECAME_READY = 17,
    SHM_LOG_EVENT_READINESS_BECAME_UNAVAILABLE = 18
} shm_log_event_code;

typedef struct shm_log_record_s
{
    uint32_t version;
    uint32_t category;
    uint32_t event_code;

    uint64_t timestamp_us;
    uint64_t origin_id;

    uint64_t mapper_id;
    uint64_t segmentor_id;
    uint64_t package_id;
    uint64_t segment_id;

    int64_t value0;
    int64_t value1;
    int64_t value2;
    int64_t value3;

    char message[256];
} shm_log_record;

typedef void (*shm_error_log_sink_fn)(const shm_log_record* record, void* user_data);
typedef void (*shm_warning_log_sink_fn)(const shm_log_record* record, void* user_data);
typedef void (*shm_info_log_sink_fn)(const shm_log_record* record, void* user_data);
typedef void (*shm_debug_log_sink_fn)(const shm_log_record* record, void* user_data);

#endif
