#include <vulkan/vulkan.h>
#include "result.h"
#include "types.h"
#include "context.h"

#ifndef DESCRIPTORS_H
#define DESCRIPTORS_H

typedef VkDescriptorSetLayoutBinding  Binding;
typedef VkDescriptorSetLayout         Layout;
typedef VkPipelineLayout              PipelineLayout;

static inline Binding binding_new(u32 binding, VkDescriptorType descriptor_type) {
    const VkDescriptorSetLayoutBinding _binding = {
        .binding = binding,
        .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
        .descriptorCount = 1,
        .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
    };

    return _binding;
}

static inline Layout layout_new(Context* context, Binding* bindings, u32 binding_count) {
    VkDescriptorSetLayout layout = {0};

    if (!context || !bindings || binding_count == 0) {
        log_error("layout_new()");
        return layout;
    }
    
    const VkDescriptorSetLayoutCreateInfo create_info = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .bindingCount = binding_count,
        .pBindings = bindings,
    };

    check_result(vkCreateDescriptorSetLayout(context->device, &create_info, NULL, &layout), "vkCreateDescriptorSetLayout()");

    return layout;
}

static inline PipelineLayout pipeline_layout_new(Context* context, Layout* layout, u32 count) {
    const VkPipelineLayoutCreateInfo create_info = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount = count,
        .pSetLayouts = layout,
    };

    PipelineLayout pipeline_layout = {0};
    check_result(vkCreatePipelineLayout(context->device, &create_info, NULL, &pipeline_layout), "vkCreatePipelineLayout()");
    return pipeline_layout;
}

#endif