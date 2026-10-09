#ifndef SHARE_MEMORY_H_
#define SHARE_MEMORY_H_

#define SHARE_MEMORY_VERSION_MAJOR (1)
#define SHARE_MEMORY_VERSION_MINOR (0)
#define SHARE_MEMORY_VERSION_PATCH (0)

#include <stdint.h>
#include <stddef.h>


#define SHM_PROVIDER (1u)
#define SHM_USER (0u)

#define SHM_EC_OK (0)
#define SHM_EC_PATH_IS_NULL (-1)
#define SHM_EC_ADDR_IS_NULL (-2)
#define SHM_EC_SHM_OPEN_FAILED (-3)
#define SHM_EC_SHM_OPEN_TIMEOUT (-4)
#define SHM_EC_FTRUNCATE_FAILED (-5)
#define SHM_EC_MMAP_FAILED (-6)
#define SHM_EC_FSTAT_FAILED (-7)
#define SHM_EC_FSTAT_TIMEOUT (-8)
#define SHM_EC_IS_PROVIDER_INVALID (-9)
#define SHM_EC_SIZE_INVALID (-10)


#ifdef __cplusplus
extern "C" {
#endif

    /// @brief 初始化共享内存
    /// @param path 
    /// @param addr 
    /// @param size 
    /// @param is_provider 
    /// @param timeout_ms User 类型时初始化超时时间，Provider 忽略
    /// @return 成功返回0，失败返回错误码
    /// @note 对于 Provider 类型的共享内存，会采用 O_CREAT 并且重新 ftruncate
    /// @note 对于 User 类型的共享内存，会在 shm_open 和 fstat 阶段多次尝试直到超时，最长超时2x timeout_ms
    int InitShareMemory(const char* path, void** addr, size_t size, uint8_t is_provider, size_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif
