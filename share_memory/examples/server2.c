#include <stdio.h>
#include <unistd.h>
#include "share_memory/share_memory.h"
#include "header.h"
#include "log/log.h"


int main()
{
    InitLog("s2", LOG_INFO);
    unlink("/dev/shm" SHM2_PATH);
    MyStruct1* obj1 = NULL;
    MyStruct2* obj2 = NULL;
    LOG(LOG_INFO, "sim waitting...\n");
    sleep(3);
    int ret = SHM_EC_OK;
    ret = InitShareMemory(SHM2_PATH, (void**)&obj2, SHM2_SIZE, SHM_PROVIDER, 0);
    if (ret != SHM_EC_OK) {
        LOG(LOG_ERR, "InitShareMemory "SHM2_PATH" failed. ec %d\n", ret);
    } else {
        LOG(LOG_INFO, "InitShareMemory "SHM2_PATH" success\n");
    }
    
    ret = InitShareMemory(SHM1_PATH, (void**)&obj1, SHM1_SIZE, SHM_USER, 5000);
    if (ret != SHM_EC_OK) {
        LOG(LOG_ERR, "InitShareMemory "SHM1_PATH" failed. ec %d\n", ret);
    } else {
        LOG(LOG_INFO, "InitShareMemory "SHM1_PATH" success\n");
    }
    DeinitLog();
    return 0;
}
