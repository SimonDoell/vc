#include "vc.h"
#include "allocation.h"
#include "reflection.h"

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

struct VcContext {
    VkInstance instance;
    VkPhysicalDevice physical_device;
    VkDevice device;
    VkQueue queue;
    VkCommandPool cmd_pool;
    VkCommandBuffer cmd_buffer;
};

VcContext vcCreateContext(void) {
    log_error(0, "Created context");
    return NULL;
}

void vcDestroyContext(VcContext context) {
    if (!context) return;
}

#ifdef __cplusplus
}
#endif // __cplusplus