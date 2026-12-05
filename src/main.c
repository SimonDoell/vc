#include <stdio.h>
#include <string.h>
#include "vc.h"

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
    
    VcLayoutBinding binding[] = {
        vcLayoutBindingCreate(context, 0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER),
        vcLayoutBindingCreate(context, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER),
        vcLayoutBindingCreate(context, 2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER),
    };

    VcLayout layout[] = {vcLayoutCreate(context, binding, countof(binding))};

    VcPipelineLayout pipeline_layout = vcPipelineLayoutCreate(context, layout, 1);

    vcPipelineLayoutFree(context, pipeline_layout);
    vcLayoutFree(context, layout, countof(layout));
    vcContextFree(&context);
    return 0;
}