#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include <vulkan/vulkan.h>

#ifndef VC_H
#define VC_H

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

typedef struct VcContext*             VcContext;
typedef struct VcBuffer*              VcBuffer;
typedef struct VcCommandBuffer*       VcCommandBuffer;

typedef VkDescriptorSetLayoutBinding  VcSetLayoutBinding;
typedef VkDescriptorSetLayout         VcSetLayout;
typedef VkDescriptorSet               VcSet;
typedef VkPipelineLayout              VcPipelineLayout;
typedef VkShaderModule                VcShader;
typedef VkPipeline                    VcPipeline;

VcContext vcContextCreate(void);
const VkPhysicalDeviceProperties* vcContextDeviceProperties(VcContext context);
const VkPhysicalDeviceMemoryProperties* vcContextDeviceMemoryProperties(VcContext context);
void vcContextFree(VcContext* context);

VcBuffer vcBufferCreate(VcContext context, VkDeviceSize capacity, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties);
void* vcBufferMap(VcContext context, VcBuffer buffer);
void vcBufferUnmap(VcContext context, VcBuffer buffer, void** mapped);
void vcBufferFree(VcContext context, VcBuffer* buffer);

VcSetLayoutBinding vcLayoutBindingCreate(VcContext context, uint32_t binding, VkDescriptorType descriptor_type);
VcSetLayout vcLayoutCreate(VcContext context, VcSetLayoutBinding* bindings, uint32_t binding_count);
void vcLayoutFree(VcContext context, VcSetLayout* layouts, uint32_t layout_count);
VcPipelineLayout vcPipelineLayoutCreate(VcContext context, VcSetLayout* layouts, uint32_t layout_count);
void vcPipelineLayoutFree(VcContext context, VcPipelineLayout layout);

VcShader vcShaderCreate(VcContext context, unsigned char* shader_source, unsigned int shader_len);
void vcShaderFree(VcContext context, VcShader* shader);

VcPipeline vcPipelineCreate(VcContext context, VcPipelineLayout pipeline_layout, VcShader shader);
void vcPipelineFree(VcContext context, VcPipeline* pipeline);

// VcCommandPool vcCommandPoolCreate(VcContext context, VkCommandPoolCreateFlags usage);
// void vcCommandPoolFree(VcContext context, VcCommandPool* cmd_pool);

VcCommandBuffer vcCommandBufferCreate(VcContext context, VkCommandPoolCreateFlags usage, uint32_t commandBufferCount);
void vcCommandBufferBegin(VcCommandBuffer buffer);
void vcCommandBufferEnd(VcCommandBuffer buffer);
void vcCommandBufferFree(VcContext context, VcCommandBuffer* buffer);

#ifdef __cplusplus
}
#endif // __cplusplus

#endif // VC_H