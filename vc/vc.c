#include "vc.h"

#ifndef countof
#define countof(arr) (sizeof(arr)/sizeof(arr[0]))
#endif

typedef struct {
    char _;
} VcDeviceAllocator;

struct VcContext {
    VkInstance instance;
    
    VkPhysicalDevice physical_device;
    VkDevice device;

    VkQueue queue;
    uint32_t selected_queue;

    // Properties for querying information about the device
    VkPhysicalDeviceProperties physical_properties;
    VkPhysicalDeviceMemoryProperties memory_properties;

    VkCommandPool cmd_pool;
    VkCommandBuffer cmd_buffer;

    // allocators for allocating buffers etc
    VcDeviceAllocator device_allocator;
};

struct VcShader {
    uint32_t* set_buffer_count;
    uint32_t set_count;
    VkShaderModule shader; // can be NULL
    VkPipelineLayout layout;
    VkPipeline pipeline;
    VkFence fence;
};

struct VcBuffer {
    VkBuffer buffer;
    VkDeviceMemory memory;
    VkDeviceSize capacity;
};

struct VcBufferSet {
    VkDescriptorPool pool;
    VkDescriptorSetLayout layout;
    VkDescriptorSet set;
    uint32_t buffer_count;
};

/*
 * SPIR-V representation                Vulkan descriptor type
 * Uniform + BufferBlock decoration     VK_DESCRIPTOR_TYPE_STORAGE_BUFFER
 * Uniform + Block decoration           VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER
 * StorageBuffer + Block decoration     VK_DESCRIPTOR_TYPE_STORAGE_BUFFER
 * 
 * OpName %13 "DataBuffer"
 * 
 * OpDecorate %12 ArrayStride 4
 * OpDecorate %13 BufferBlock
 * 
 * OpDecorate %15 DescriptorSet 0
 * OpDecorate %15 Binding 0
 * 
 * %12 = OpTypeRuntimeArray %float
 * %13 = OpTypeStruct %12
 * %14 = OpTypePointer Uniform %13
 * %15 = OpVariable %14 Uniform
 */

static inline void log_error(const char* message) {
    fprintf(stderr, "[ERROR] %s\n", message);
}

static inline void check_result(VkResult result, const char* message, const char* file, int line) {
    if (result != VK_SUCCESS) {
        fprintf(stderr, "[FATAL CODE %i | %s at %i] %s\n", (int)result, file, line, message);
        abort();
    }
}

static inline uint32_t find_memory_type(VcContext context, uint32_t type_filter, VkMemoryPropertyFlags properties) {
    VkPhysicalDeviceMemoryProperties mem_props;
    vkGetPhysicalDeviceMemoryProperties(context->physical_device, &mem_props);
    
    for (uint32_t i = 0; i < mem_props.memoryTypeCount; i++)
        if ((type_filter & (1 << i)) && (mem_props.memoryTypes[i].propertyFlags & properties) == properties)
            return i;
    
    check_result(VK_ERROR_FRAGMENTATION, "Failed to find suitable memory type!", __FILE__, __LINE__);
    return UINT32_MAX;
}

static inline VcDeviceAllocator vcDeviceAllocatorCreate(void) {
    return (VcDeviceAllocator){0};
}

static inline void vcDeviceAllocatorFree(VcDeviceAllocator* allocator) {
    if (!allocator) return;
}

static inline VkDeviceMemory vcDeviceAllocatorAllocateMemory(
    VcContext context,
    VkMemoryRequirements requirements,
    VkMemoryPropertyFlags properties
) {
    uint32_t mem_type = find_memory_type(context, requirements.memoryTypeBits, properties);

    VkMemoryAllocateInfo alloc_info = {
        .sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize  = requirements.size,
        .memoryTypeIndex = mem_type,
    };

    VkDeviceMemory memory;
    check_result(vkAllocateMemory(context->device, &alloc_info, NULL, &memory), "vkAllocateMemory() failed",    __FILE__, __LINE__);

    return memory;
}

static inline void vkDeviceAllocatorFreeMemory(VcContext context, VkDeviceMemory memory) {
    if (!memory) return;
    vkFreeMemory(context->device, memory, NULL);
}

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
    context->selected_queue  = selected_queue;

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
    vkGetDeviceQueue(context->device, context->selected_queue, 0, &context->queue);
}

static inline void create_cmd_buffers(VcContext context) {
    if (!context) return;

    const VkCommandPoolCreateInfo pool_create_info = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .queueFamilyIndex = context->selected_queue,
        .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
    };

    check_result(vkCreateCommandPool(context->device, &pool_create_info, NULL, &context->cmd_pool), "vkCreateCommandPool() failed", __FILE__, __LINE__);

    const VkCommandBufferAllocateInfo alloc_info = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool = context->cmd_pool,
        .commandBufferCount = 1,
        .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
    };

    check_result(vkAllocateCommandBuffers(context->device, &alloc_info, &context->cmd_buffer), "vkAllocateCommandBuffers() failed", __FILE__, __LINE__);
}

VcContext vcContextCreate(void) {
    VcContext context = (VcContext)calloc(1, sizeof(struct VcContext));
    create_instance(&context->instance);
    select_phyiscal_device(context);
    vkGetPhysicalDeviceProperties(context->physical_device, &context->physical_properties);
    vkGetPhysicalDeviceMemoryProperties(context->physical_device, &context->memory_properties);
    create_cmd_buffers(context);
    context->device_allocator = vcDeviceAllocatorCreate();
    return context;
}

void vcContextFree(VcContext context) {
    if (!context) return;
    vkFreeCommandBuffers(context->device, context->cmd_pool, 1, &context->cmd_buffer);
    vkDestroyCommandPool(context->device, context->cmd_pool, NULL);
    vcDeviceAllocatorFree(&context->device_allocator);
    vkDestroyDevice(context->device, NULL);
    vkDestroyInstance(context->instance, NULL);
    free(context);
}

VkPhysicalDeviceProperties* vcContextGetPhysicalDeviceProperties(VcContext context) {
    if (!context) return NULL;
    return &context->physical_properties;
}

VkPhysicalDeviceMemoryProperties* vcContextGetDeviceMemoryProperties(VcContext context) {
    if (!context) return NULL;
    return &context->memory_properties;
}

VcBuffer vcBufferCreate(VcContext context, uint32_t capacity) {
    VcBuffer buffer = (VcBuffer)calloc(1, sizeof(struct VcBuffer));
    buffer->capacity = (VkDeviceSize)capacity;
    
    const VkBufferCreateInfo create_info = {
        .sType       = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size        = capacity,
        .usage       = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
    };
    
    check_result(vkCreateBuffer(context->device, &create_info, NULL, &buffer->buffer), "vkCreateBuffer() failed", __FILE__, __LINE__);

    VkMemoryRequirements mem_reqs = {0};
    vkGetBufferMemoryRequirements(context->device, buffer->buffer, &mem_reqs);

    buffer->memory = vcDeviceAllocatorAllocateMemory(context, mem_reqs, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT | VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);
    
    check_result(vkBindBufferMemory(context->device, buffer->buffer, buffer->memory, 0), "vkBindBufferMemory() failed", __FILE__, __LINE__);

    return buffer;
}

void vcBufferFree(VcContext context, VcBuffer buffer) {
    if (!context || !buffer) return;
    vkDestroyBuffer(context->device, buffer->buffer, NULL);
    vkDeviceAllocatorFreeMemory(context, buffer->memory);
    free(buffer);
}

void vcBufferCopyInto(VcContext context, VcBuffer buffer, void* ptr) {
    if (!context || !buffer || !ptr) return;
    void* data = NULL;
    vkMapMemory(context->device, buffer->memory, 0, buffer->capacity, 0, &data);
    memcpy(data, ptr, buffer->capacity);
    vkUnmapMemory(context->device, buffer->memory);
}

void vcBufferCopyFrom(VcContext context, VcBuffer buffer, void* ptr) {
    if (!context || !buffer || !ptr) return;
    void* data = NULL;
    vkMapMemory(context->device, buffer->memory, 0, buffer->capacity, 0, &data);
    memcpy(ptr, data, buffer->capacity);
    vkUnmapMemory(context->device, buffer->memory);
}

VcBufferSet vcBufferSetCreate(VcContext context, VcBuffer* buffer_arr, uint32_t buffer_count) {
    VcBufferSet set = (VcBufferSet)calloc(1, sizeof(struct VcBufferSet));
    set->buffer_count = buffer_count;

    VkDescriptorSetLayoutBinding bindings[buffer_count];
    for (uint32_t i = 0; i < buffer_count; ++i) {
        bindings[i] = (VkDescriptorSetLayoutBinding){
            .binding         = i,
            .descriptorCount = 1,
            .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
            .stageFlags      = VK_SHADER_STAGE_COMPUTE_BIT,
        };
    }

    const VkDescriptorPoolSize size = {
        .type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
        .descriptorCount = buffer_count,
    };

    const VkDescriptorPoolCreateInfo pool_create_info = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .maxSets = 1,
        .pPoolSizes = &size,
        .poolSizeCount = 1,
    };

    check_result(vkCreateDescriptorPool(context->device, &pool_create_info, NULL, &set->pool), "vkCreateDescriptorPool() failed", __FILE__, __LINE__);

    const VkDescriptorSetLayoutCreateInfo create_info = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .bindingCount = buffer_count,
        .pBindings = bindings,
    };
    
    check_result(vkCreateDescriptorSetLayout(context->device, &create_info, NULL, &set->layout), "vkCreateDescriptorSetLayout() failed", __FILE__, __LINE__);

    const VkDescriptorSetAllocateInfo alloc_info = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .descriptorSetCount = 1,
        .descriptorPool = set->pool,
        .pSetLayouts = &set->layout,
    };
    
    check_result(vkAllocateDescriptorSets(context->device, &alloc_info, &set->set), "vkAllocateDescriptorSets() failed", __FILE__, __LINE__);

    VkDescriptorBufferInfo buffer_info[buffer_count];
    VkWriteDescriptorSet writes[buffer_count];
    
    for (uint32_t i = 0; i < buffer_count; ++i) {
        buffer_info[i] = (VkDescriptorBufferInfo){
            .buffer = buffer_arr[i]->buffer,
            .offset = 0,
            .range  = buffer_arr[i]->capacity,
        };
        
        writes[i] = (VkWriteDescriptorSet){
            .sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
            .dstSet          = set->set,
            .dstBinding      = i,
            .descriptorCount = 1,
            .pBufferInfo     = &buffer_info[i],
        };
    }
    
    vkUpdateDescriptorSets(context->device, buffer_count, writes, 0, NULL);

    return set;
}

void vcBufferSetFree(VcContext context, VcBufferSet set) {
    if (!context || !set) return;
    vkDestroyDescriptorSetLayout(context->device, set->layout, NULL);
    vkDestroyDescriptorPool(context->device, set->pool, NULL);
    free(set);
}

VcShader vcShaderCreate(VcContext context, unsigned char* bytes, unsigned int length) {
    VcShader shader  = (VcShader)calloc(1, sizeof(struct VcShader));
    shader->pipeline = NULL; // later lazy-created in vcShaderBind
    uint32_t* words  = (uint32_t*)bytes;

    if (words[0] != 0x07230203) log_error("Wrong magic number in shader creation!");
    if (length % 4 != 0) log_error("Wrong length of shader; Must satisfy length % 4 == 0!");

    for (uint32_t i = 0; i < shader->set_count; ++i) {
        printf("%i\n", (int)shader->set_buffer_count[i]);
    }
    
    const VkShaderModuleCreateInfo create_info = {
        .sType    = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .codeSize = (size_t)length,
        .pCode    = words,
    };
    
    check_result(vkCreateShaderModule(context->device, &create_info, NULL, &shader->shader), "vkCreateShaderModule() failed", __FILE__, __LINE__);

    const VkFenceCreateInfo fence_create = {.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,};
    check_result(vkCreateFence(context->device, &fence_create, NULL, &shader->fence), "vkCreateFence() failed", __FILE__, __LINE__);

    return shader;
}

void vcShaderFree(VcContext context, VcShader shader) {
    if (!context || !shader) return;
    if (shader->shader) {
        vkDestroyShaderModule(context->device, shader->shader, NULL);
    } else {
        vkDestroyPipelineLayout(context->device, shader->layout, NULL);
        vkDestroyPipeline(context->device, shader->pipeline, NULL);
    }
    vkDestroyFence(context->device, shader->fence, NULL);
    free(shader);
}

void vcShaderDispatch(VcContext context, VcShader shader, VcBufferSet* set_array, uint32_t set_count, uint32_t groupCountX, uint32_t groupCountY, uint32_t groupCountZ) {
    if (shader->shader) {
        VkDescriptorSetLayout layouts[set_count];
        for (uint32_t i = 0; i < set_count; ++i)
            layouts[i] = set_array[i]->layout;
        
        const VkPipelineLayoutCreateInfo layout_create_info = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
            .setLayoutCount = set_count,
            .pSetLayouts = layouts,
        };

        check_result(vkCreatePipelineLayout(context->device, &layout_create_info, NULL, &shader->layout), "vkCreatePipelineLayout() failed", __FILE__, __LINE__);

        const VkPipelineShaderStageCreateInfo create_info = {
            .sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .stage  = VK_SHADER_STAGE_COMPUTE_BIT,
            .module = shader->shader,
            .pName  = "main", // entry point name
        };
        
        const VkComputePipelineCreateInfo pipeline_create_info = {
            .sType  = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
            .stage  = create_info,
            .layout = shader->layout,
        };

        check_result(vkCreateComputePipelines(context->device, NULL, 1, &pipeline_create_info, NULL, &shader->pipeline), "vkCreateComputePipelines() failed", __FILE__, __LINE__);

        vkDestroyShaderModule(context->device, shader->shader, NULL);
        shader->shader = NULL;
    }

    VkDescriptorSet sets[set_count];
    for (uint32_t i = 0; i < set_count; ++i)
        sets[i] = set_array[i]->set;


    const VkCommandBufferBeginInfo begin = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
    };
    
    vkBeginCommandBuffer(context->cmd_buffer, &begin);
    vkCmdBindPipeline(context->cmd_buffer, VK_PIPELINE_BIND_POINT_COMPUTE, shader->pipeline);
    vkCmdBindDescriptorSets(context->cmd_buffer, VK_PIPELINE_BIND_POINT_COMPUTE, shader->layout, 0, set_count, sets, 0, NULL);
    vkCmdDispatch(context->cmd_buffer, groupCountX, groupCountY, groupCountZ);
    vkEndCommandBuffer(context->cmd_buffer);

    const VkSubmitInfo submit = {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .commandBufferCount = 1,
        .pCommandBuffers = &context->cmd_buffer,
    };
    
    vkQueueSubmit(context->queue, 1, &submit, shader->fence);

    vkWaitForFences(context->device, 1, &shader->fence, VK_TRUE, UINT64_MAX);

    vkResetFences(context->device, 1, &shader->fence);
}