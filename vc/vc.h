#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#include <vulkan/vulkan.h>
#include "callback.h"

#ifndef VC_H
#define VC_H

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

typedef struct VcContext* VcContext;

VcContext vcCreateContext(void);
void vcDestroyContext(VcContext context);

#ifdef __cplusplus
}
#endif // __cplusplus

#endif // VC_H


// #include <vulkan/vulkan.h>
// #include <stdio.h>
// #include <stdint.h>
// #include <stdlib.h>
// #include <string.h>
// #include <stdbool.h>

// #ifndef VC_H
// #define VC_H

// #ifdef __cplusplus
// extern "C" {
// #endif // __cplusplus

// typedef struct VcContext*     VcContext;
// typedef struct VcShader*      VcShader;
// typedef struct VcBuffer*      VcBuffer;
// typedef struct VcBufferSet*   VcBufferSet;

// VcContext vcContextCreate(void);
// void vcContextFree(VcContext context);
// VkPhysicalDeviceProperties* vcContextGetPhysicalDeviceProperties(VcContext context);
// VkPhysicalDeviceMemoryProperties* vcContextGetDeviceMemoryProperties(VcContext context);

// VcShader vcShaderCreate(VcContext context, unsigned char* bytes, unsigned int length);
// void vcShaderFree(VcContext context, VcShader shader);
// void vcShaderDispatch(VcContext context, VcShader shader, VcBufferSet* set_array, uint32_t set_count, uint32_t groupCountX, uint32_t groupCountY, uint32_t groupCountZ);

// VcBuffer vcBufferCreate(VcContext context, uint64_t size);
// void vcBufferFree(VcContext context, VcBuffer buffer);
// void vcBufferCopyInto(VcContext context, VcBuffer buffer, void* ptr);
// void vcBufferCopyFrom(VcContext context, VcBuffer buffer, void* ptr);

// VcBufferSet vcBufferSetCreate(VcContext context, VcBuffer* buffer_arr, uint32_t buffer_count);
// void vcBufferSetFree(VcContext context, VcBufferSet set);

// #ifdef __cplusplus
// }
// #endif // __cplusplus

// #endif // VC_H