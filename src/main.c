#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <vulkan/vulkan_core.h>
#include "main.shader"
#include "builder.h"

// static inline VbBytecode shader_square(void) {
//     VbBuilder builder = vbCreateBuilder();
//     // VbBuffer buffer = vbBindBuffer(builder, 0, 0, VB_TYPE_FLOAT);
//     VbFunction function = vbCreateFunction(builder, VB_TYPE_VOID);
//     {
//         VbFloat arg0 = {vbFunctionAddParameter(function, VB_TYPE_FLOAT)};
//         VbUint  arg1 = {vbFunctionAddParameter(function, VB_TYPE_UINT )};
//     }
//     vbEndFunction(function);
//     VbEntryPoint main = vbCreateEntryPoint(builder, "main", 64, 1, 1);
//     {
//     }
//     vbEndEntryPoint(main);
//     return vbBuilderGetBytecode(builder);
// }

static inline VbBytecode shader_square(void) {
    VbBuilder builder = vbCreateBuilder();

    VbFunction function0 = vbCreateFunction(builder, vbTypeFloat(builder));
    {
        VbFloat arg0 = {vbFunctionAddParameter(builder, vbTypeFloat(builder))};
        
        vbFunctionReturnValue(builder, function0, arg0.value);
    }
    vbEndFunction(builder, function0);

    VbFunction function1 = vbCreateFunction(builder, vbTypeVoid(builder));
    {
        VbFloat arg0 = {vbFunctionAddParameter(builder, vbTypeFloat(builder))};
        VbInt   arg1 = {vbFunctionAddParameter(builder, vbTypeInt(builder))};
    }
    vbEndFunction(builder, function1);

    VbEntryPoint main = vbCreateEntryPoint(builder, "main", 64, 1, 1);
    {
        
    }
    vbEndEntryPoint(builder, main);

    return vbBuilderGetBytecode(builder);
}

int main(void) {
    VbBytecode bytecode = shader_square();
    system("mkdir -p spirv");
    vbBytecodeDumpToFile(&bytecode, "./spirv/bytecode.spv");
    if (system("spirv-dis ./spirv/bytecode.spv")) return 0;
    printf("\n");
    system("spirv-val ./spirv/bytecode.spv");
    free(bytecode.words);
    return 0;
}







// static inline uint32_t find_mem_type(VkPhysicalDevice phyiscal_device, uint32_t mem_filter, VkMemoryPropertyFlags mem_flags) {
//     VkPhysicalDeviceMemoryProperties mem_props;
//     vkGetPhysicalDeviceMemoryProperties(phyiscal_device, &mem_props);

//     for (uint32_t i = 0; i < mem_props.memoryTypeCount; ++i) {
//         if (mem_filter & (1 << i) && (mem_props.memoryTypes[i].propertyFlags & mem_flags) == mem_flags) {
//             return i;
//         }
//     }

//     return UINT32_MAX;
// }

// int main(void) {
//     VkInstance instance = NULL;
//     VkPhysicalDevice physical_device = NULL;
//     VkDevice device = NULL;
//     uint32_t selected_queue = UINT32_MAX;
//     VkQueue queue = NULL;
//     VkCommandPool cmd_pool = NULL;
//     VkCommandBuffer cmd_buffer = NULL;

//     VbBytecode bytecode = shader_square();
//     vbBytecodeDumpToFile(&bytecode, "./bytecode");
    
//     {
//         const VkApplicationInfo app_info = {
//             .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
//             .apiVersion = VK_API_VERSION_1_2,
//             .applicationVersion = VK_MAKE_VERSION(1, 0, 0),
//         };
        
//         const VkInstanceCreateInfo create_info = {
//             .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
//             .pApplicationInfo = &app_info,

//             #ifndef NDEBUG
//                 .enabledLayerCount = 1,
//                 .ppEnabledLayerNames = (const char*[]){"VK_LAYER_KHRONOS_validation"},
//             #endif
//         };

//         VkResult result = vkCreateInstance(&create_info, NULL, &instance);

//         if (result != VK_SUCCESS) {
//             printf("Instance creation failed!\n");
//             return 0;
//         } else printf("Instance creation successfull!\n");
//     }

//     do {
//         uint32_t physical_device_count = 0;
//         vkEnumeratePhysicalDevices(instance, &physical_device_count, NULL);
//         VkPhysicalDevice* physical_devices = malloc(physical_device_count * sizeof(VkPhysicalDevice));
//         vkEnumeratePhysicalDevices(instance, &physical_device_count, physical_devices);
        
//         VkPhysicalDeviceProperties* properties = malloc(physical_device_count * sizeof(VkPhysicalDeviceProperties));
//         uint32_t* queue_properties_count = malloc(physical_device_count * sizeof(uint32_t));
//         VkQueueFamilyProperties** queue_properties = malloc(physical_device_count * sizeof(VkQueueFamilyProperties*));

//         for (uint32_t i = 0; i < physical_device_count; ++i) {
//             vkGetPhysicalDeviceProperties(physical_devices[i], &properties[i]);
//             printf("Device %i: %s\n", i, properties[i].deviceName);
//         }

//         for (uint32_t i = 0; i < physical_device_count; ++i) {
//             vkGetPhysicalDeviceQueueFamilyProperties(physical_devices[i], &queue_properties_count[i], NULL);
//             queue_properties[i] = malloc(queue_properties_count[i] * sizeof(VkQueueFamilyProperties));
//             vkGetPhysicalDeviceQueueFamilyProperties(physical_devices[i], &queue_properties_count[i], queue_properties[i]);
//         }

//         for (uint32_t i = 0; i < physical_device_count; ++i) {
//             if (!physical_device && (properties[i].deviceType & VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)) {
//                 for (uint32_t j = 0; j < queue_properties_count[i]; ++j) {
//                     if (!physical_device && queue_properties[i][j].queueFlags & VK_QUEUE_COMPUTE_BIT) {
//                         physical_device = physical_devices[i];
//                         selected_queue = j;
//                         printf("Chose device: %s\n", properties[i].deviceName);
//                         break;
//                     }
//                 }
//             }
//         }

//         for (uint32_t i = 0; i < physical_device_count; ++i) {
//             if (!physical_device && (properties[i].deviceType & VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU)) {
//                 for (uint32_t j = 0; j < queue_properties_count[i]; ++j) {
//                     if (!physical_device && queue_properties[i][j].queueFlags & VK_QUEUE_COMPUTE_BIT) {
//                         physical_device = physical_devices[i];
//                         selected_queue = j;
//                         printf("Chose device: %s\n", properties[i].deviceName);
//                         break;
//                     }
//                 }
//             }
//         }

//         free(physical_devices);
//         free(properties);
//         free(queue_properties_count);
//         for (uint32_t i = 0; i < physical_device_count; ++i)
//             free(queue_properties[i]);
//         free(queue_properties);

//         if (!physical_device) {
//             printf("Could not find compatible device with compute queue!\n");
//             return 0;
//         }

//         const VkDeviceQueueCreateInfo queue_create_info = {
//             .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
//             .queueCount = 1,
//             .queueFamilyIndex = selected_queue,
//             .pQueuePriorities = (float[]){1.0f},
//         };

//         const VkDeviceCreateInfo create_info = {
//             .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
//             .queueCreateInfoCount = 1,
//             .pQueueCreateInfos = &queue_create_info,
//         };

//         VkResult result = vkCreateDevice(physical_device, &create_info, NULL, &device);

//         if (result != VK_SUCCESS) {
//             printf("Could not create queue!\n");
//             return 0;
//         }

//         vkGetDeviceQueue(device, selected_queue, 0, &queue);
//     } while (0);

//     {
//         const VkCommandPoolCreateInfo create_info = {
//             .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
//             .queueFamilyIndex = selected_queue,
//         };

//         VkResult result = vkCreateCommandPool(device, &create_info, NULL, &cmd_pool);

//         if (result != VK_SUCCESS) {
//             printf("Error creating cmd pool!\n");
//             return 0;
//         }

//         const VkCommandBufferAllocateInfo alloc_info = {
//             .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
//             .commandPool = cmd_pool,
//             .commandBufferCount = 1,
//         };

//         result = vkAllocateCommandBuffers(device, &alloc_info, &cmd_buffer);

//         if (result != VK_SUCCESS) {
//             printf("Error creating cmd buffer!\n");
//             return 0;
//         }
//     }

//     VkPipeline pipeline = NULL;
//     VkPipelineLayout pipeline_layout = NULL;
//     VkDescriptorSetLayout set_layout = NULL;

//     {
//         const VkDescriptorSetLayoutBinding bindings[] = {
//             (VkDescriptorSetLayoutBinding){
//                 .binding = 0,
//                 .descriptorCount = 1,
//                 .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
//                 .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
//             },
//         };
        
//         const VkDescriptorSetLayoutCreateInfo set_create_info = {
//             .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
//             .bindingCount = countof(bindings),
//             .pBindings = bindings,
//         };
        
//         VkResult result = vkCreateDescriptorSetLayout(device, &set_create_info, NULL, &set_layout);

//         if (result != VK_SUCCESS) {
//             printf("Failed to create descriptor set layout!\n");
//             return 0;
//         }
        
//         const VkPipelineLayoutCreateInfo layout_create_info = {
//             .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
//             .pSetLayouts = &set_layout,
//             .setLayoutCount = 1,
//         };

//         result = vkCreatePipelineLayout(device, &layout_create_info, NULL, &pipeline_layout);

//         if (result != VK_SUCCESS) {
//             printf("Failed to create pipeline layout!\n");
//             return 0;
//         }

//         const VkShaderModuleCreateInfo module_create_info = {
//             .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
//             .pCode = bytecode.words,
//             .codeSize = bytecode.count * sizeof(uint32_t),
//         };
        
//         VkShaderModule shader_module = NULL;

//         result = vkCreateShaderModule(device, &module_create_info, NULL, &shader_module);

//         if (result != VK_SUCCESS) {
//             printf("Failed to create shader module!\n");
//             return 0;
//         }
        
//         const VkPipelineShaderStageCreateInfo stage = {
//             .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
//             .pName = "main",
//             .module = shader_module,
//             .stage = VK_SHADER_STAGE_COMPUTE_BIT,
//         };
        
//         const VkComputePipelineCreateInfo create_info = {
//             .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
//             .stage = stage,
//             .layout = pipeline_layout,
//         };
        
//         result = vkCreateComputePipelines(device, NULL, 1, &create_info, NULL, &pipeline);

//         if (result != VK_SUCCESS) {
//             printf("Failed to create compute pipeline!\n");
//             return 0;
//         }

//         vkDestroyShaderModule(device, shader_module, NULL);
//     }

//     VkDeviceMemory memory = NULL;
//     VkBuffer buffer = NULL;
//     VkDeviceSize size = 1024 * sizeof(float);

//     {
//         const VkBufferCreateInfo create_info = {
//             .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
//             .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
//             .size = size,
//             .usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
//         };

//         VkResult result = vkCreateBuffer(device, &create_info, NULL, &buffer);

//         if (result != VK_SUCCESS) {
//             printf("Failed to create buffer!\n");
//             return 0;
//         }

//         VkMemoryRequirements mem_reqs = {0};

//         vkGetBufferMemoryRequirements(device, buffer, &mem_reqs);

//         const VkMemoryAllocateInfo alloc_info = {
//             .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
//             .allocationSize = mem_reqs.size,
//             .memoryTypeIndex = find_mem_type(physical_device, mem_reqs.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT),
//         };

//         result = vkAllocateMemory(device, &alloc_info, NULL, &memory);

//         if (result != VK_SUCCESS) {
//             printf("Failed to allocate memory!\n");
//             return 0;
//         }

//         result = vkBindBufferMemory(device, buffer, memory, 0);

//         if (result != VK_SUCCESS) {
//             printf("Failed to bind buffer!\n");
//             return 0;
//         }
//     }

//     VkDescriptorPool desc_pool = NULL;
//     VkDescriptorSet desc_set = NULL;

//     {
//         const VkDescriptorPoolSize pool_sizes[] = {
//             (VkDescriptorPoolSize){
//                 .descriptorCount = 1,
//                 .type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
//             },
//         };
        
//         const VkDescriptorPoolCreateInfo create_info = {
//             .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
//             .maxSets = 1,
//             .poolSizeCount = countof(pool_sizes),
//             .pPoolSizes = pool_sizes,
//             .flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT,
//         };

//         VkResult result = vkCreateDescriptorPool(device, &create_info, NULL, &desc_pool);

//         if (result != VK_SUCCESS) {
//             printf("Failed to create descriptor pool!\n");
//             return 0;
//         }

//         const VkDescriptorSetAllocateInfo alloc_info = {
//             .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
//             .descriptorPool = desc_pool,
//             .descriptorSetCount = 1,
//             .pSetLayouts = &set_layout,
//         };

//         result = vkAllocateDescriptorSets(device, &alloc_info, &desc_set);

//         if (result != VK_SUCCESS) {
//             printf("Failaed to allocate descriptor sets!\n");
//             return 0;
//         }

//         const VkDescriptorBufferInfo buffer_info = {
//             .buffer = buffer,
//             .offset = 0,
//             .range  = VK_WHOLE_SIZE,
//         };

//         const VkWriteDescriptorSet write = {
//             .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
//             .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
//             .dstSet = desc_set,
//             .dstBinding = 0,
//             .pBufferInfo = &buffer_info,
//             .descriptorCount = 1,
//         };

//         vkUpdateDescriptorSets(device, 1, &write, 0, NULL);
//     }

//     float values[1024] = {0};
//     for (uint32_t i = 0; i < countof(values); ++i)
//         values[i] = (float)i;

//     for (uint32_t i = 0; i < 11; ++i)
//         printf("%f ", (double)values[i]);
//     printf("\n");

//     void* data = NULL;
//     vkMapMemory(device, memory, 0, size, 0, &data);
    
//     memcpy(data, values, countof(values) * sizeof(float));
    
//     vkUnmapMemory(device, memory);
//     data = NULL;

//     {
//         const VkCommandBufferBeginInfo begin_info = {
//             .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
//             .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
//         };
        
//         vkBeginCommandBuffer(cmd_buffer, &begin_info);
//         vkCmdBindPipeline(cmd_buffer, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
//         vkCmdBindDescriptorSets(cmd_buffer, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline_layout, 0, 1, &desc_set, 0, NULL);
//         vkCmdDispatch(cmd_buffer, 4, 1, 1);
//         vkEndCommandBuffer(cmd_buffer);

//         const VkFenceCreateInfo create_info = {
//             .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
//             .flags = 0,
//         };
        
//         VkFence fence = NULL;
//         vkCreateFence(device, &create_info, NULL, &fence);
        
//         const VkSubmitInfo submit_infos[] = {
//             (VkSubmitInfo){
//                 .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
//                 .commandBufferCount = 1,
//                 .pCommandBuffers = &cmd_buffer,
//             },
//         };
        
//         vkQueueSubmit(queue, countof(submit_infos), submit_infos, fence);

//         vkWaitForFences(device, 1, &fence, VK_TRUE, UINT64_MAX);

//         vkDestroyFence(device, fence, NULL);
//     }

//     vkMapMemory(device, memory, 0, size, 0, &data);

//     memcpy(values, data, countof(values) * sizeof(float));
    
//     vkUnmapMemory(device, memory);
//     data = NULL;

//     for (uint32_t i = 0; i < 11; ++i)
//         printf("%f ", (double)values[i]);
//     printf("\n");

//     free(bytecode.words);

//     vkFreeDescriptorSets(device, desc_pool, 1, &desc_set);
//     vkDestroyDescriptorPool(device, desc_pool, NULL);
//     vkDestroyBuffer(device, buffer, NULL);
//     vkFreeMemory(device, memory, NULL);
//     vkDestroyDescriptorSetLayout(device, set_layout, NULL);
//     vkDestroyPipelineLayout(device, pipeline_layout, NULL);
//     vkDestroyPipeline(device, pipeline, NULL);
//     vkFreeCommandBuffers(device, cmd_pool, 1, &cmd_buffer);
//     vkDestroyCommandPool(device, cmd_pool, NULL);
//     vkDestroyDevice(device, NULL);
//     vkDestroyInstance(instance, NULL);
//     return 0;
// }