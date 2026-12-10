#include "vc.h"

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

#define countof(arr) (sizeof(arr)/sizeof(arr[0]))

struct VcContext {
    VkInstance instance;
    VkPhysicalDevice physical_device;
    VkPhysicalDeviceProperties physical_properties;
    VkPhysicalDeviceMemoryProperties memory_properties;
    VkDevice device;
    VkQueue qeue;
    uint32_t selected_queu;
};

struct VcBuffer {
    VkDescriptorBufferInfo info;
    VkDeviceMemory memory;
    VkDeviceSize capacity;
    VkBufferUsageFlags usage;
};

struct VcCommandBuffer {
    VkCommandPool pool;
    VkCommandBuffer buffer;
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

static inline uint32_t* load_spirv_shader(const char* file_path, uint64_t* code_size) {
    if (!file_path || !code_size) return NULL;

    FILE* f = fopen(file_path, "rb");

    if (!f) {
        fclose(f);
        return NULL;
    }

    fseek(f, 0, SEEK_END);
    uint64_t size = (uint64_t)ftell(f);
    fseek(f, 0, SEEK_SET);

    uint32_t* buffer = malloc(size);

    if (!buffer) {
        fclose(f);
        return NULL;
    }
    
    uint64_t read = fread(buffer, 1, size, f);

    fclose(f);

    if (size != read) {
        free(buffer);
        return NULL;
    }

    *code_size = size;

    return buffer;
}

static inline bool check_validation_layer_support(void) {
    uint32_t layer_count;
    vkEnumerateInstanceLayerProperties(&layer_count, NULL);
    VkLayerProperties properties[layer_count];
    vkEnumerateInstanceLayerProperties(&layer_count, properties);

    for (uint32_t i = 0; i < layer_count; ++i) {
        printf("Found layer: %s\n", properties[i].layerName);
        if (strcmp(properties[i].layerName, "VK_LAYER_KHRONOS_validation") == 0)
            return true;
    }

    return false;
}

VcContext vcContextCreate(void) {
    VcContext context = calloc(1, sizeof(struct VcContext));

    #ifdef NDEBUG
        const bool enableValidationLayers = false;
    #else
        const bool enableValidationLayers = true;
    #endif // NDEBUG

    const char* validationLayers[] = {
        "VK_LAYER_KHRONOS_validation"
    };

    const bool validationLayerSupported = check_validation_layer_support();

    if (enableValidationLayers && !validationLayerSupported) {
        log_error("Validation layers not suported!");
        abort();
    }

    // --- Instance creation ---
    const VkApplicationInfo app_info = {
        .sType              = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pApplicationName   = "vc",
        .applicationVersion = VK_MAKE_VERSION(1, 0, 0),
        .apiVersion         = VK_API_VERSION_1_3,
    };

    VkInstanceCreateInfo create_info = {
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pApplicationInfo = &app_info,
    #ifndef NDEBUG
        .enabledLayerCount = countof(validationLayers),
        .ppEnabledLayerNames = validationLayers,
    #endif // NDEBUG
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

    if (selected_device == UINT32_MAX) {
        fprintf(stderr, "Could not find compatible device!\n");
        abort();
    }

    context->physical_device = devices[selected_device];
    context->selected_queu   = selected_queu;
    vkGetPhysicalDeviceMemoryProperties(context->physical_device, &context->memory_properties);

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

const VkPhysicalDeviceProperties* vcContextDeviceProperties(VcContext context) {
    if (!context) return NULL;
    return &context->physical_properties;
}

const VkPhysicalDeviceMemoryProperties* vcContextDeviceMemoryProperties(VcContext context) {
    if (!context) return NULL;
    return &context->memory_properties;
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
    if (!context) return NULL;
    
    VcBuffer buffer     = calloc(1, sizeof(struct VcBuffer));
    buffer->capacity    = capacity;
    buffer->usage       = usage;
    buffer->info.offset = 0;
    buffer->info.range  = capacity;

    const VkBufferCreateInfo create_info = {
        .sType       = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size        = capacity,
        .usage       = usage,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
    };

    check_result(vkCreateBuffer(context->device, &create_info, NULL, &buffer->info.buffer), "vkCreateBuffer() failed");

    VkMemoryRequirements mem_reqs = {0};
    vkGetBufferMemoryRequirements(context->device, buffer->info.buffer, &mem_reqs);

    uint32_t mem_type = find_memory_type(context, mem_reqs.memoryTypeBits, properties);

    VkMemoryAllocateInfo alloc_info = {
        .sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize  = mem_reqs.size,
        .memoryTypeIndex = mem_type,
    };

    check_result(vkAllocateMemory(context->device, &alloc_info, NULL, &buffer->memory), "vkAllocateMemory() failed");
    check_result(vkBindBufferMemory(context->device, buffer->info.buffer, buffer->memory, 0), "vkBindBufferMemory() failed");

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
    vkDestroyBuffer(context->device, (*buffer)->info.buffer, NULL);
    vkFreeMemory(context->device, (*buffer)->memory, NULL);
    free(*buffer);
    *buffer = NULL;
}

VcSetLayoutBinding vcLayoutBindingCreate(VcContext context, uint32_t binding, VkDescriptorType descriptor_type) {
    VcSetLayoutBinding layout_binding = {0};

    if (!context) return layout_binding;

    layout_binding.binding = binding;
    layout_binding.descriptorType = descriptor_type;
    layout_binding.descriptorCount = 1;
    layout_binding.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;

    return layout_binding;
}

VcSetLayout vcLayoutCreate(VcContext context, VcSetLayoutBinding* bindings, uint32_t binding_count) {
    VcSetLayout layout = {0};

    if (!context || !bindings || binding_count == 0) {
        log_error("layout_new()");
        return layout;
    }
    
    const VkDescriptorSetLayoutCreateInfo create_info = {
        .sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .bindingCount = binding_count,
        .pBindings    = bindings,
    };

    check_result(vkCreateDescriptorSetLayout(context->device, &create_info, NULL, &layout), "vkCreateDescriptorSetLayout()");

    return layout;
}

void vcLayoutFree(VcContext context, VcSetLayout* layouts, uint32_t layout_count) {
    if (!context || !layouts || !layout_count) return;

    for (uint32_t i = 0; i < layout_count; ++i) {
        vkDestroyDescriptorSetLayout(context->device, layouts[i], NULL);
        layouts[i] = NULL;
    }
}

VcPipelineLayout vcPipelineLayoutCreate(VcContext context, VcSetLayout* layouts, uint32_t layout_count) {
    const VkPipelineLayoutCreateInfo create_info = {
        .sType          = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount = layout_count,
        .pSetLayouts    = layouts,
    };

    VcPipelineLayout pipeline_layout = {0};
    check_result(vkCreatePipelineLayout(context->device, &create_info, NULL, &pipeline_layout), "vkCreatePipelineLayout()");
    return pipeline_layout;
}

void vcPipelineLayoutFree(VcContext context, VcPipelineLayout layout) {
    if (!context || !layout) return;
    vkDestroyPipelineLayout(context->device, layout, NULL);
}

VcShader vcShaderCreate(VcContext context, unsigned char* shader_source, unsigned int shader_len) {
    if (!shader_source) return NULL;

    const VkShaderModuleCreateInfo create_info = {
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .codeSize = (size_t)shader_len,
        .pCode = (const uint32_t*)shader_source,
    };

    VcShader shader;
    check_result(vkCreateShaderModule(context->device, &create_info, NULL, &shader), "vkCreateShaderModule() failed");

    return shader;
}

void vcShaderFree(VcContext context, VcShader* shader) {
    if (!shader || !*shader) return;
    vkDestroyShaderModule(context->device, *shader, NULL);
    *shader = NULL;
}

VcPipeline vcPipelineCreate(VcContext context, VcPipelineLayout pipeline_layout, VcShader shader) {
    if (!context || !pipeline_layout || !shader) return NULL;

    const VkPipelineShaderStageCreateInfo create_info = {
        .sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
        .stage  = VK_SHADER_STAGE_COMPUTE_BIT,
        .module = shader,
        .pName  = "main", // entry point name
    };
    
    const VkComputePipelineCreateInfo pipeline_create_info = {
        .sType  = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
        .stage  = create_info,
        .layout = pipeline_layout,
    };

    VcPipeline pipeline;
    check_result(vkCreateComputePipelines(context->device, NULL, 1, &pipeline_create_info, NULL, &pipeline), "vkCreateComputePipelines() failed");

    return pipeline;
}

void vcPipelineFree(VcContext context, VcPipeline* pipeline) {
    if (!pipeline || !*pipeline) return;
    vkDestroyPipeline(context->device, *pipeline, NULL);
    *pipeline = NULL;
}

/*
 * VK_COMMAND_POOL_CREATE_TRANSIENT_BIT specifies that command buffers
 *      allocated from the pool will be short-lived,
 *      meaning that they will be reset or freed in a relatively short timeframe.
 *      This flag may be used by the implementation to control
 *      memory allocation behavior within the pool.
 * 
 * VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT allows any command buffer
 *      allocated from a pool to be individually reset to the initial state;
 *      either by calling vkResetCommandBuffer, or via the implicit reset when calling vkBeginCommandBuffer.
 *      If this flag is not set on a pool, then vkResetCommandBuffer must not be
 *      called for any command buffer allocated from that pool.
 * 
 * VK_COMMAND_POOL_CREATE_PROTECTED_BIT specifies that command
 *      buffers allocated from the pool are protected command buffers.
 */
// VcCommandPool vcCommandPoolCreate(VcContext context, VkCommandPoolCreateFlags usage) {
//     const VkCommandPoolCreateInfo create_info = {
//         .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
//         .queueFamilyIndex = context->selected_queu,
//         .flags = usage,
//     };

//     VcCommandPool cmd_pool;
//     check_result(vkCreateCommandPool(context->device, &create_info, NULL, &cmd_pool), "vkCreateCommandPool() failed");
//     return cmd_pool;
// }

// void vcCommandPoolFree(VcContext context, VcCommandPool* cmd_pool) {
//     if (!context || !cmd_pool || !*cmd_pool) return;
//     vkDestroyCommandPool(context->device, *cmd_pool, NULL);
//     *cmd_pool = NULL;
// }

VcCommandBuffer vcCommandBufferCreate(VcContext context, VkCommandPoolCreateFlags usage, uint32_t commandBufferCount) {
    VcCommandBuffer cmd_buffer = malloc(sizeof(struct VcCommandBuffer));

    const VkCommandPoolCreateInfo create_info = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .queueFamilyIndex = context->selected_queu,
        .flags = usage,
    };

    check_result(vkCreateCommandPool(context->device, &create_info, NULL, &cmd_buffer->pool), "vkCreateCommandPool() failed");

    const VkCommandBufferAllocateInfo alloc_info = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool = cmd_buffer->pool,
        .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = commandBufferCount,
    };

    check_result(vkAllocateCommandBuffers(context->device, &alloc_info, &cmd_buffer->buffer), "vkAllocateCommandBuffers() failed");
    
    return cmd_buffer;
}

void vcCommandBufferBegin(VcCommandBuffer buffer) {
    if (!buffer) return;
    const VkCommandBufferBeginInfo begin_info = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags = 0,
    };

    vkBeginCommandBuffer(buffer->buffer, &begin_info);
}

void vcCommandBufferEnd(VcCommandBuffer buffer) {
    if (!buffer) return;
    vkEndCommandBuffer(buffer->buffer);
}

void vcCommandBufferFree(VcContext context, VcCommandBuffer* buffer) {
    if (!buffer || !context || !*buffer) return;
    vkDestroyCommandPool(context->device, (*buffer)->pool, NULL);
    free(*buffer);
    *buffer = NULL;
}

#ifdef __cplusplus
}
#endif // __cplusplus