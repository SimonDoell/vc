#include <stdio.h>
#include <stdlib.h>
#include <vulkan/vulkan.h>

#ifndef RESULT_H
#define RESULT_H

static inline void log_error(const char* str) {
    fprintf(stderr, "[ERROR] %s\n", str);
}

static inline void check_result(VkResult result, const char* str) {
    if (result != VK_SUCCESS) {
        fprintf(stderr, "[CODE %i] %s\n", (int)result, str);
        abort();
    }
}

#endif