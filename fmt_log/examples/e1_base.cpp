#include "fmt_log/fmt_log.hpp"

int main() {
    LOG(INFO, "Hello, {}!", "world");
    return 0;
}