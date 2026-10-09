#pragma once
#include <stdint.h>

struct MyStruct1 {
    uint32_t v;
    uint8_t a;
    uint8_t b;
    uint8_t c;
    uint8_t d;
};
typedef struct MyStruct1 MyStruct1;
#define SHM1_PATH "/my_shm1"
#define SHM1_SIZE sizeof(MyStruct1)

struct MyStruct2 {
    uint32_t w;
    uint32_t vv;
    uint64_t aaa;
};
typedef struct MyStruct2 MyStruct2;
#define SHM2_PATH "/my_shm2"
#define SHM2_SIZE sizeof(MyStruct2)
