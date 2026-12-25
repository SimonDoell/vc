#include <stdint.h>
#include <vulkan/vulkan.h>

#ifndef ALLOCATION_H
#define ALLOCATION_H

typedef struct VaAllocator* VaAllocator;
typedef struct VaAllocationInfo* VaAllocationInfo;

VkBuffer vaAllocateBuffer(VaAllocator allocator, const VkBufferCreateInfo* creation_info, VaAllocationInfo* allocation_info);

#endif // ALLOCATION_H