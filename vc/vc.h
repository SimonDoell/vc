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

typedef VkDescriptorSetLayoutBinding  VcLayoutBinding;
typedef VkDescriptorSetLayout         VcLayout;
typedef VkPipelineLayout              VcPipelineLayout;

VcContext vcContextCreate(void);
const VkPhysicalDeviceProperties* vcContextDeviceProperties(VcContext context);
const VkPhysicalDeviceMemoryProperties* vcContextDeviceMemoryProperties(VcContext context);
void vcContextFree(VcContext* context);

VcBuffer vcBufferCreate(VcContext context, VkDeviceSize capacity, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties);
void* vcBufferMap(VcContext context, VcBuffer buffer);
void vcBufferUnmap(VcContext context, VcBuffer buffer, void** mapped);
void vcBufferFree(VcContext context, VcBuffer* buffer);

VcLayoutBinding vcLayoutBindingCreate(VcContext context, uint32_t binding, VkDescriptorType descriptor_type);
VcLayout vcLayoutCreate(VcContext context, VcLayoutBinding* bindings, uint32_t binding_count);
void vcLayoutFree(VcContext context, VcLayout* layouts, uint32_t layout_count);
VcPipelineLayout vcPipelineLayoutCreate(VcContext context, VcLayout* layouts, uint32_t layout_count);
void vcPipelineLayoutFree(VcContext context, VcPipelineLayout layout);

#ifdef __cplusplus
}
#endif // __cplusplus

#endif // VC_H