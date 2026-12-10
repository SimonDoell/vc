#include "vc.h"

#ifndef countof
#define countof(arr) (sizeof(arr)/sizeof(arr[0]))
#endif

static inline void check_result(VkResult result, const char* message, const char* file, int line) {
    if (result != VK_SUCCESS) {
        fprintf(stderr, "[FATAL CODE %i | %s at %i] %s\n", (int)result, file, line, message);
        abort();
    }
}

typedef struct {
    int _;
} VcDeviceAllocator;

static inline VcDeviceAllocator vcDeviceAllocatorCreate(void);
static inline void vcDeviceAllocatorFree(VcDeviceAllocator* allocator) {
    if (!allocator) return;
}

struct VcContext {
    VkInstance instance;
    VkPhysicalDevice physical_device;
    VkDevice device;
    VkQueue queue;

    // Properties for querying information about the device
    VkPhysicalDeviceProperties physical_properties;
    VkPhysicalDeviceMemoryProperties memory_properties;

    // allocators for allocating buffers etc
    VcDeviceAllocator device_allocator;
};

struct VcShader {
    VkDescriptorSetLayout layout;
    VkShaderModule shader;
};

struct VcBuffer {
    uint64_t size;
    VkBuffer buffer;
};

struct VcBufferSet {
    VkDescriptorSetLayout layout;
    VkDescriptorSet set;
};

static inline bool check_validation_layer_supported(void) {
    uint32_t count;
    vkEnumerateInstanceLayerProperties(&count, NULL);
    VkLayerProperties props[count];
    vkEnumerateInstanceLayerProperties(&count, props);

    for (uint32_t i = 0; i < count; ++i)
        if (strncmp(props[i].layerName, "VK_LAYER_KHRONOS_validation", 25) == 0)
            return true;

    return false;
}

static inline void create_instance(VkInstance* instance) {
    if (!instance) return;

    #ifndef NDEBUG
    const bool enableValidationLayers = true;
    #else
    const bool enableValidationLayers = false;
    #endif
    
    const bool validationLayersSupported = check_validation_layer_supported();

    if (enableValidationLayers && !validationLayersSupported)
        check_result(VK_ERROR_VALIDATION_FAILED, "Validation layers are not supported/installed!", __FILE__, __LINE__);

    const char* layers[] = {"VK_LAYER_KHRONOS_validation"};

    VkApplicationInfo app_info = {
        .sType              = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .applicationVersion = VK_MAKE_VERSION(1, 0, 0),
        .pApplicationName   = "vc",
        .apiVersion         = VK_API_VERSION_1_0,
    };
    
    VkInstanceCreateInfo create_info = {
        .sType               = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pApplicationInfo    = &app_info,
        
        #ifndef NDEBUG
        .enabledLayerCount   = countof(layers),
        .ppEnabledLayerNames = layers,
        #endif
    };

    check_result(vkCreateInstance(&create_info, NULL, instance), "vkCreateInstance() failed", __FILE__, __LINE__);
}

static inline void select_phyiscal_device(VcContext context) {
    if (!context) return;

    uint32_t count;
    check_result(vkEnumeratePhysicalDevices(context->instance, &count, NULL), "vkEnumeratePhysicalDevices() failed", __FILE__, __LINE__);
    VkPhysicalDevice devices[count];
    check_result(vkEnumeratePhysicalDevices(context->instance, &count, devices), "vkEnumeratePhysicalDevices() failed", __FILE__, __LINE__);

    uint32_t selected_device = UINT32_MAX;
    uint32_t selected_queue  = 0;
    
    for (uint32_t i = 0; i < count; ++i) {
        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(devices[i], &props);

        uint32_t queue_family_count;
        vkGetPhysicalDeviceQueueFamilyProperties(devices[i], &queue_family_count, NULL);
        VkQueueFamilyProperties queue_props[queue_family_count];
        vkGetPhysicalDeviceQueueFamilyProperties(devices[i], &queue_family_count, queue_props);

        uint32_t selected_queue_temp = 0;
        bool found_compute_queue = false;

        for (uint32_t j = 0; j < queue_family_count; ++j) {
            if (queue_props[j].queueFlags & VK_QUEUE_COMPUTE_BIT) {
                found_compute_queue = true;
                selected_queue_temp = j;
            }
        }

        if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU && found_compute_queue) {
            selected_device = i;
            selected_queue = selected_queue_temp;
            break;
        }

        if (found_compute_queue && selected_device == UINT32_MAX) {
            selected_device = i;
            selected_queue = selected_queue_temp;
        }
    }

    context->physical_device = devices[selected_device];

    const VkDeviceQueueCreateInfo queue_info = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
        .queueFamilyIndex = selected_queue,
        .queueCount = 1,
        .pQueuePriorities = (float[]){1.0f},
    };

    const VkDeviceCreateInfo device_info = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .queueCreateInfoCount = 1,
        .pQueueCreateInfos = &queue_info,
    };
    
    check_result(vkCreateDevice(context->physical_device, &device_info, NULL, &context->device), "vkCreateDevice() failed", __FILE__, __LINE__);
    vkGetDeviceQueue(context->device, selected_queue, 0, &context->queue);
}

VcContext vcContextCreate(void) {
    VcContext context = (VcContext)calloc(1, sizeof(struct VcContext));
    create_instance(&context->instance);
    select_phyiscal_device(context);
    vkGetPhysicalDeviceProperties(context->physical_device, &context->physical_properties);
    vkGetPhysicalDeviceMemoryProperties(context->physical_device, &context->memory_properties);
    return context;
}

void vcContextFree(VcContext context) {
    if (!context) return;
    vcDeviceAllocatorFree(&context->device_allocator);
    vkDestroyDevice(context->device, NULL);
    vkDestroyInstance(context->instance, NULL);
}

VkPhysicalDeviceProperties* vcContextGetPhysicalDeviceProperties(VcContext context) {
    if (!context) return NULL;
    return &context->physical_properties;
}

VkPhysicalDeviceMemoryProperties* vcContextGetDeviceMemoryProperties(VcContext context) {
    if (!context) return NULL;
    return &context->memory_properties;
}


VcShader vcShaderCreate(VcContext context, unsigned char* bytes, unsigned int length) {
    VcShader shader = (VcShader)calloc(1, sizeof(struct VcShader));

    const VkShaderModuleCreateInfo create_info = {
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .codeSize = (size_t)length,
        .pCode = (uint32_t*)bytes,
    };
    
    check_result(vkCreateShaderModule(context->device, &create_info, NULL, &shader->shader), "vkCreateShaderModule() failed", __FILE__, __LINE__);

    return shader;
}

void vcShaderFree(VcContext context, VcShader shader) {
    if (!context || !shader) return;
    vkDestroyShaderModule(context->device, shader->shader, NULL);
}