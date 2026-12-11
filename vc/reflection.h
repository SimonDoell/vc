#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>

#ifndef REFLECTION_H
#define REFLECTION_H

typedef enum {
    OpName                = 5,
    OpMemberName          = 6,
    OpString              = 7,
    OpEntryPoint          = 15,
    OpTypePointer         = 32,
    OpTypeForwardPointer  = 39,
    OpVariable            = 59,
    OpDecorate            = 71,
    OpDecorationGroup     = 73,
    OpGroupDecorate       = 74,
    OpGroupMemberDecorate = 75,
    OpDecorateId          = 332,
} SpvOp;

typedef enum {
    DecorationBufferBlock   = 3,
    DecorationArrayStride   = 6,
    DecorationBuiltIn       = 11,
    DecorationIndex         = 32,
    DecorationBinding       = 33,
    DecorationDescriptorSet = 34,
} SpvDecoration;

typedef enum {
    StorageClassUniformConstant = 0,
    StorageClassInput           = 1,
    StorageClassUniform         = 2,
    StorageClassOutput          = 3,
    StorageClassWorkgroup       = 4,
    StorageClassCrossWorkgroup  = 5,
    StorageClassPrivate         = 6,
    StorageClassFunction        = 7,
    StorageClassGeneric         = 8,
    StorageClassPushConstant    = 9,
    StorageClassAtomicCounter   = 10,
    StorageClassImage           = 11,
    StorageClassStorageBuffer   = 12,
} SpvStorageClass;

typedef struct {
    uint32_t id;
    uint32_t binding;
    uint32_t descriptor_set;
    uint32_t storage_class;
    bool has_buffer_block;
} SpvReflection;

static inline int _spv_reflection_cmp(const void* a, const void* b) {
    const SpvReflection* spv_a = (const SpvReflection*)a;
    const SpvReflection* spv_b = (const SpvReflection*)b;

    if (spv_a->descriptor_set == spv_b->descriptor_set) {
        return 0;
    } else if (spv_a->descriptor_set > spv_b->descriptor_set) {
        return 1;
    } else {
        return -1;
    }
}

static inline SpvReflection* reflect_shader(const uint32_t* words, uint32_t word_count, uint32_t* reflection_count) {
    SpvReflection* reflections = NULL;
    *reflection_count = 0;

    // --- Collect Variables ---
    for (uint32_t i = 5; i < word_count;) {
        uint16_t count   = words[i] >> 16;
        uint16_t op_code = words[i] & 0xFFFF;

        if (op_code == OpVariable) {
            uint32_t target        = words[i + 2];
            uint32_t storage_class = words[i + 3];

            bool keep_var = false;

            switch (storage_class) {
                case StorageClassUniform:
                case StorageClassUniformConstant:
                case StorageClassStorageBuffer:
                    {keep_var = true;  break;}
                default:
                    {keep_var = false; break;}
            }

            if (keep_var) {
                reflections = realloc(reflections, ++(*reflection_count) * sizeof(SpvReflection));

                reflections[*reflection_count - 1] = (SpvReflection){
                    .id               = target,
                    .storage_class    = storage_class,
                    .binding          = UINT32_MAX,
                    .descriptor_set   = UINT32_MAX,
                    .has_buffer_block = false,
                };
            }
        }

        i += count;
    }

    // --- Use OpDecorate with found variables ---
    for (uint32_t i = 5; i < word_count;) {
        uint16_t count   = words[i] >> 16;
        uint16_t op_code = words[i] & 0xFFFF;

        if (op_code == OpDecorate) {
            bool optional_value = (count > 3);
            uint32_t target     = words[i + 1];
            uint32_t decoration = words[i + 2];
            uint32_t optional   = (optional_value ? words[i + 3] : UINT32_MAX);

            // Linear search lookup
            uint32_t arr_index = UINT32_MAX;
            for (uint32_t j = 0; j < *reflection_count; ++j)
                if (reflections[j].id == target)
                    arr_index = j;
            
            if (arr_index != UINT32_MAX) {
                SpvReflection* reflection = &reflections[arr_index];

                switch (decoration) {
                    case DecorationBinding:       {reflection->binding          = optional; break;}
                    case DecorationDescriptorSet: {reflection->descriptor_set   = optional; break;}
                    case DecorationBufferBlock:   {reflection->has_buffer_block = true;     break;}
                }
            }
        }
        
        i += count;
    }

    qsort(reflections, *reflection_count, sizeof(SpvReflection), _spv_reflection_cmp);

    return reflections;
}

#endif // REFLECTION_H