#include "share_memory/share_memory.h"

#include <errno.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>


#define SHM_RETRY_INTERVAL_MS (5u)

static int InitShareMemoryProvider(const char* path, void** addr, size_t size)
{
    int ret = 0;
    int shm_fd = shm_open(path, O_RDWR | O_CREAT, 0666);
    if (shm_fd == -1) {
        return SHM_EC_SHM_OPEN_FAILED;
    }

    ret = ftruncate(shm_fd, size);
    if (ret < 0) {
        (void)close(shm_fd);
        return SHM_EC_FTRUNCATE_FAILED;
    }

    *addr = (void*)mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (*addr == MAP_FAILED) {
        (void)close(shm_fd);
        return SHM_EC_MMAP_FAILED;
    }
    (void)close(shm_fd);
    return SHM_EC_OK;
}

static int InitShareMemoryUser(const char* path, void** addr, size_t size, size_t timeout_ms)
{
    int shm_fd = -1;
    size_t retry_times = timeout_ms / SHM_RETRY_INTERVAL_MS;
    for (size_t i = 0; i < retry_times; ++i) {
        shm_fd = shm_open(path, O_RDWR, 0);
        if (shm_fd >= 0) {
            break;
        }
        // Only retry when the object has not been created yet.
        if (errno != ENOENT) {
            return SHM_EC_SHM_OPEN_FAILED;
        }
        (void)usleep(SHM_RETRY_INTERVAL_MS * 1000u);
    }
    if (shm_fd < 0) {
        return SHM_EC_SHM_OPEN_TIMEOUT;
    }

    int size_ready_flag = 0;
    for (size_t i = 0; i < retry_times; ++i) {
        struct stat st;
        if (fstat(shm_fd, &st) != 0) {
            (void)close(shm_fd);
            return SHM_EC_FSTAT_FAILED;
        }
        if (st.st_size >= (off_t)size) {
            size_ready_flag = 1;
            break;
        }
        (void)usleep(SHM_RETRY_INTERVAL_MS * 1000u);
    }
    if (size_ready_flag != 1) {
        (void)close(shm_fd);
        return SHM_EC_FSTAT_TIMEOUT;
    }

    *addr = (void*)mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (*addr == MAP_FAILED) {
        (void)close(shm_fd);
        return SHM_EC_MMAP_FAILED;
    }
    (void)close(shm_fd);
    return SHM_EC_OK;
}

/// @brief 
/// @param path 
/// @param addr 
/// @param size 
/// @param is_provider 
/// @return 
int InitShareMemory(const char* path, void** addr, size_t size, uint8_t is_provider, size_t timeout_ms)
{
    if (path == NULL) {
        return SHM_EC_PATH_IS_NULL;
    }
    if (addr == NULL) {
        return SHM_EC_ADDR_IS_NULL;
    }
    if (size == 0u) {
        return SHM_EC_SIZE_INVALID;
    }
    *addr = NULL;

    if (is_provider == SHM_PROVIDER) {
        return InitShareMemoryProvider(path, addr, size);
    }
    if (is_provider == SHM_USER) {
        return InitShareMemoryUser(path, addr, size, timeout_ms);
    }
    return SHM_EC_IS_PROVIDER_INVALID;
}
