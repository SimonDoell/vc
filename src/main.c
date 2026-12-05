#include <stdio.h>
#include <string.h>
#include "vc.h"
#include "main.h"

#define countof(arr) (sizeof(arr)/sizeof(arr[0]))

static inline const char* device_type_to_string(VkPhysicalDeviceType device_type) {
    switch (device_type) {
        case VK_PHYSICAL_DEVICE_TYPE_OTHER:          return "Other"; break;
        case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU: return "Integrated GPU"; break;
        case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:   return "Discrete GPU"; break;
        case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:    return "Virtual GPU"; break;
        case VK_PHYSICAL_DEVICE_TYPE_CPU:            return "CPU"; break;
        case VK_PHYSICAL_DEVICE_TYPE_MAX_ENUM:       return "[ERROR] MAX_ENUM"; break;
    }
}

int main(void) {
    VcContext context = vcContextCreate();
    printf("Chose device: %s (%s)\n", vcContextDeviceProperties(context)->deviceName, device_type_to_string(vcContextDeviceProperties(context)->deviceType));

    VcBuffer buffer = vcBufferCreate(context, sizeof(float) * 1024, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    
    void* mapped = vcBufferMap(context, buffer);
    float values[1024] = {0};
    for (uint32_t i = 0; i < countof(values); ++i)
        values[i] = (float)i;
    memcpy(mapped, values, sizeof(values));
    vcBufferUnmap(context, buffer, &mapped);
    
    VcLayoutBinding binding[] = {vcLayoutBindingCreate(context, 0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)};
    VcLayout layout[] = {vcLayoutCreate(context, binding, countof(binding))};
    VcPipelineLayout pipeline_layout = vcPipelineLayoutCreate(context, layout, 1);
    VcShader shader = vcShaderCreate(context, build_shaders_main_spv, build_shaders_main_spv_len);

    VcPipeline pipeline = vcPipelineCreate(context, pipeline_layout, shader);

    mapped = vcBufferMap(context, buffer);
    memcpy(values, mapped, sizeof(values));
    vcBufferUnmap(context, buffer, &mapped);

    for (uint32_t i = 0; i < 10; ++i)
        printf("%f ", (double)values[i]);
    printf("\n");

    vcPipelineFree(context, &pipeline);
    vcShaderFree(context, &shader);
    vcPipelineLayoutFree(context, pipeline_layout);
    vcLayoutFree(context, layout, countof(layout));
    vcBufferFree(context, &buffer);
    vcContextFree(&context);
    return 0;
}