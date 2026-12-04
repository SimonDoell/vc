#include "vc.h"

#ifdef __cplusplus
extern "C" {
#endif

struct VcContext {
    VkInstance instance;
    VkPhysicalDevice physical_device;
    VkPhysicalDeviceProperties physical_properties;
    VkDevice device;
    VkQueue qeue;
};

struct VcBuffer {
    VkBuffer buffer;
    VkDeviceMemory memory;
    VkDeviceSize capacity;
};

static inline void log_error(const char* str) {
    fprintf(stderr, "[ERROR] %s\n", str);
}

static inline void check_result(VkResult result, const char* str) {
    if (result != VK_SUCCESS) {
        fprintf(stderr, "[CODE %i] %s\n", (int)result, str);
        abort();
    }
}

static inline uint32_t find_memory_type(VcContext context, uint32_t type_filter, VkMemoryPropertyFlags properties) {
    VkPhysicalDeviceMemoryProperties mem_props;
    vkGetPhysicalDeviceMemoryProperties(context->physical_device, &mem_props);
    
    for (uint32_t i = 0; i < mem_props.memoryTypeCount; i++)
        if ((type_filter & (1 << i)) && (mem_props.memoryTypes[i].propertyFlags & properties) == properties)
            return i;
    
    log_error("Failed to find suitable memory type!");
    return UINT32_MAX;
}

VcContext vcContextCreate(void) {
    VcContext context = calloc(1, sizeof(struct VcContext));

    // --- Instance creation ---
    const VkApplicationInfo app_info = {
        .sType              = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pApplicationName   = "vc",
        .pEngineName        = "vc",
        .applicationVersion = VK_MAKE_VERSION(0, 1, 0),
        .engineVersion      = VK_MAKE_VERSION(0, 1, 0),
        .apiVersion         = VK_API_VERSION_1_3,
    };

    const VkInstanceCreateInfo create_info = {
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pApplicationInfo = &app_info,
    };

    check_result(vkCreateInstance(&create_info, NULL, &context->instance), "vkCreateInstance() failed");

    // --- Physical device selection ---
    uint32_t device_count = 0;
    check_result(vkEnumeratePhysicalDevices(context->instance, &device_count, NULL), "vkEnumeratePhysicalDevices()");
    VkPhysicalDevice devices[device_count];
    check_result(vkEnumeratePhysicalDevices(context->instance, &device_count, devices), "vkEnumeratePhysicalDevices()");

    uint32_t selected_device = UINT32_MAX;
    uint32_t selected_queu   = UINT32_MAX;
    
    for (uint32_t i = 0; i < device_count; ++i) {
        if (selected_device != UINT32_MAX) break;
        
        VkPhysicalDeviceProperties props = {0};
        vkGetPhysicalDeviceProperties(devices[i], &props);

        uint32_t queu_family_count = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(devices[i], &queu_family_count, NULL);
        VkQueueFamilyProperties queu_props[queu_family_count];
        vkGetPhysicalDeviceQueueFamilyProperties(devices[i], &queu_family_count, queu_props);

        for (uint32_t j = 0; j < queu_family_count; ++j) {
            VkQueueFamilyProperties* queu = &queu_props[j];

            if (queu->queueFlags & VK_QUEUE_COMPUTE_BIT) {
                selected_device = i;
                selected_queu   = j;
                context->physical_properties = props;
                break;
            }
        }
    }

    context->physical_device = devices[selected_device];

    // --- Create logical device ---
    const VkDeviceQueueCreateInfo queue_info = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
        .queueFamilyIndex = selected_queu,
        .queueCount = 1,
        .pQueuePriorities = (float[]){1.0f},
    };

    const VkDeviceCreateInfo device_info = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .queueCreateInfoCount = 1,
        .pQueueCreateInfos = &queue_info,
    };

    check_result(vkCreateDevice(context->physical_device, &device_info, NULL, &context->device), "vkCreateDevice() failed");

    vkGetDeviceQueue(context->device, selected_queu, 0, &context->qeue);
    
    return context;
}

const char* vcContextDeviceName(VcContext context) {
    if (!context) return NULL;
    return context->physical_properties.deviceName;
}

void vcContextFree(VcContext* context) {
    if (!context) return;
    vkDestroyDevice  ((*context)->device,   NULL);
    vkDestroyInstance((*context)->instance, NULL);
    free(*context);
    *context = NULL;
}

VcBuffer vcBufferCreate(
    VcContext context,
    VkDeviceSize capacity,
    VkBufferUsageFlags usage,
    VkMemoryPropertyFlags properties
) {
    if (!context || capacity == 0) return NULL;
    
    VcBuffer buffer = calloc(1, sizeof(struct VcBuffer));
    buffer->capacity = capacity;

    const VkBufferCreateInfo create_info = {
        .sType       = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size        = capacity,
        .usage       = usage,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
    };

    check_result(vkCreateBuffer(context->device, &create_info, NULL, &buffer->buffer), "vkCreateBuffer() failed");

    VkMemoryRequirements mem_reqs = {0};
    vkGetBufferMemoryRequirements(context->device, buffer->buffer, &mem_reqs);

    uint32_t mem_type = find_memory_type(context, mem_reqs.memoryTypeBits, properties);

    VkMemoryAllocateInfo alloc_info = {
        .sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize  = mem_reqs.size,
        .memoryTypeIndex = mem_type,
    };

    check_result(vkAllocateMemory(context->device, &alloc_info, NULL, &buffer->memory), "vkAllocateMemory() failed");
    check_result(vkBindBufferMemory(context->device, buffer->buffer, buffer->memory, 0), "vkBindBufferMemory() failed");

    return buffer;
}

void* vcBufferMap(VcContext context, VcBuffer buffer) {
    if (!context || !buffer) return NULL;

    void* mapped = NULL;
    check_result(vkMapMemory(context->device, buffer->memory, 0, buffer->capacity, 0, &mapped), "vkMapMemory() failed");

    return mapped;
}

void vcBufferUnmap(VcContext context, VcBuffer buffer, void** mapped) {
    if (!mapped || !*mapped) return;
    vkUnmapMemory(context->device, buffer->memory);
}

void vcBufferFree(VcContext context, VcBuffer* buffer) {
    if (!buffer) return;
    vkDestroyBuffer(context->device, (*buffer)->buffer, NULL);
    vkFreeMemory(context->device, (*buffer)->memory, NULL);
    free(*buffer);
    *buffer = NULL;
}



#ifdef __cplusplus
}
#endif