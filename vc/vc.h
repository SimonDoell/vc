#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <vulkan/vulkan.h>

#ifndef VC_H
#define VC_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct VcContext*             VcContext;
typedef struct VcBuffer*              VcBuffer;
typedef VkDescriptorSetLayoutBinding  VcBinding;
typedef VkDescriptorSetLayout         VcLayout;
typedef VkPipelineLayout              VcPipelineLayout;

VcContext vcContextCreate(void);
const char* vcContextDeviceName(VcContext context);
void vcContextFree(VcContext* context);

VcBuffer vcBufferCreate(VcContext context, VkDeviceSize capacity, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties);
void* vcBufferMap(VcContext context, VcBuffer buffer);
void vcBufferUnmap(VcContext context, VcBuffer buffer, void** mapped);
void vcBufferFree(VcContext context, VcBuffer* buffer);

#ifdef __cplusplus
}
#endif

#endif