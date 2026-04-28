#include <fmt/core.h>


#define LOG(level,format,...) fmt::print(stderr, "[{}:{}] " format "\n", __FILE__, __LINE__, ##__VA_ARGS__)


void TestFoo();