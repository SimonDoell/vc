#include "reflection.h"
#include "callback.h"
#include "spirv.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    const uint32_t* words;
    uint32_t word_count;
    VrReflection reflection;
} VrParser;

static inline VrParser vrCreateParser(const uint32_t* words, uint32_t word_count) {
    VrParser parser = {
        .words = words,
        .word_count = word_count,
    };

    return parser;
}

static inline void vrParseNodes(VrParser* parser) {
    
}

VrReflection vrCreateReflection(const uint32_t* words, uint32_t word_count) {
    VrParser parser = vrCreateParser(words, word_count);

    vrParseNodes(&parser);

    return parser.reflection;
}

void vrDestroyReflection(VrReflection* reflection) {
    if (!reflection) return;
    if (reflection->nodes)          free(reflection->nodes);
    if (reflection->push_constants) free(reflection->push_constants);
    *reflection = (VrReflection){0};
}

#ifdef __cplusplus
}
#endif

// typedef enum VkDescriptorType {
//     VK_DESCRIPTOR_TYPE_SAMPLER = 0,
//     VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER = 1,
//     VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE = 2,
//     VK_DESCRIPTOR_TYPE_STORAGE_IMAGE = 3,
//     VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER = 4,
//     VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER = 5,
//     VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER = 6,
//     VK_DESCRIPTOR_TYPE_STORAGE_BUFFER = 7,
//     VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC = 8,
//     VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC = 9,
//     VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT = 10,
//     VK_DESCRIPTOR_TYPE_INLINE_UNIFORM_BLOCK = 1000138000,
//     VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR = 1000150000,
//     VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_NV = 1000165000,
//     VK_DESCRIPTOR_TYPE_SAMPLE_WEIGHT_IMAGE_QCOM = 1000440000,
//     VK_DESCRIPTOR_TYPE_BLOCK_MATCH_IMAGE_QCOM = 1000440001,
//     VK_DESCRIPTOR_TYPE_TENSOR_ARM = 1000460000,
//     VK_DESCRIPTOR_TYPE_MUTABLE_EXT = 1000351000,
//     VK_DESCRIPTOR_TYPE_PARTITIONED_ACCELERATION_STRUCTURE_NV = 1000570000,
//     VK_DESCRIPTOR_TYPE_INLINE_UNIFORM_BLOCK_EXT = VK_DESCRIPTOR_TYPE_INLINE_UNIFORM_BLOCK,
//     VK_DESCRIPTOR_TYPE_MUTABLE_VALVE = VK_DESCRIPTOR_TYPE_MUTABLE_EXT,
//     VK_DESCRIPTOR_TYPE_MAX_ENUM = 0x7FFFFFFF
// } VkDescriptorType;

// static inline void vrFindEntryPoint(VrReflection* reflections, const uint32_t* words, uint32_t word_count) {}

// VrReflection vrCreateReflection(const uint32_t* words, uint32_t word_count) {
//     VrReflection reflections = {0};
//     if (!words || !word_count) return reflections;
//     if (words[0] != 0x07230203) {
//         log_error(-1, "Spirv bytecode contains false magic number");
//         return reflections;
//     }

//     return reflections;
// }

// void vrDestroyReflection(VrReflection* reflection) {
//     if (!reflection) return;
//     if (reflection->bindings)       free(reflection->bindings);
//     if (reflection->push_constants) free(reflection->push_constants);
//     *reflection = (VrReflection){0};
// }

// #ifdef __cplusplus
// }
// #endif








// static inline void vrFindEntryPoint(VrReflection* reflection, const uint32_t* words, uint32_t word_count) {
//     if (!reflection) return;

//     for (uint32_t i = 5; i < word_count;) {
//         uint16_t op_code = words[i] & UINT16_MAX;
//         uint16_t count   = words[i] >> 16;

//         if (op_code == OpEntryPoint) {
//             const char* string = (const char*)&words[i + 3];
//             uint32_t length = (uint32_t)strlen(string);
            
//             if (length >= 256) {
//                 log_error(3, "Entry point name too long (>= 256 characters)!\n");
//                 return;
//             }
            
//             memcpy((void*)(reflection->entry_point), string, length);
//             reflection->entry_point[length] = '\0';
//             break;
//         }
        
//         i += count;
//     }
// }

// static inline SpvPointers vrCollectTypePointers(const uint32_t* words, uint32_t word_count) {
//     SpvPointers pointers = {0};
    
//     for (uint32_t i = 5; i < word_count;) {
//         uint16_t op_code = words[i] & UINT16_MAX;
//         uint16_t count   = words[i] >> 16;
    
//         if (op_code == VrTypePointer) {
//             uint32_t result_id     = words[i + 1];
//             uint32_t storage_class = words[i + 2];
//             uint32_t type_id       = words[i + 3];
    
//             printf("VrTypePointer: Result ID: %2i | Type ID: %2i | Storage Class: %2i\n", (int)result_id, (int)type_id, (int)storage_class);
//         } else if (op_code == VrTypeForwardPointer) {
//             printf("VrTypeForwardPointer\n");
//         } else if (op_code == OpMemberDecorate) {
//             printf("OpMemberDecorate\n");
//         }
    
//         i += count;
//     }

//     return pointers;
// }

// static inline void vrCollectIds(VrReflection* reflection, const uint32_t* words, uint32_t word_count) {
//     if (!reflection) return;

//     for (uint32_t i = 5; i < word_count;) {
//         uint16_t op_code = words[i] & UINT16_MAX;
//         uint16_t count   = words[i] >> 16;

//         if (op_code == OpVariable) {
//             uint32_t type_id       = words[i + 1];
//             uint32_t id            = words[i + 2];
//             uint32_t storage_class = words[i + 3];

//             reflection->bindings = realloc(reflection->bindings, ++reflection->bindings_count * sizeof(*reflection->bindings));
//             reflection->bindings[reflection->bindings_count - 1] = (VrBinding){
//                 .id              = id,
//                 .type_id         = type_id,
//                 .set             = UINT32_MAX,
//                 .binding         = UINT32_MAX,
//                 .storage_class   = storage_class,
//                 .descriptor_type = UINT32_MAX,
//             };
//         }

//         i += count;
//     }
// }

// static inline VrBinding* vrBindingLinearSearch(VrReflection* reflection, uint32_t target_id) {
//     for (uint32_t i = 0; i < reflection->bindings_count; ++i)
//         if (reflection->bindings[i].id == target_id)
//             return &reflection->bindings[i];
//     return NULL;
// }

// static inline void vrCollectDecorations(VrReflection* reflection, const uint32_t* words, uint32_t word_count) {
//     if (!reflection) return;

//     for (uint32_t i = 5; i < word_count;) {
//         uint16_t op_code = words[i] & UINT16_MAX;
//         uint16_t count   = words[i] >> 16;

//         if (op_code == OpDecorate) {
//             uint32_t target_id  = words[i + 1];
//             uint32_t decoration = words[i + 2];

//             VrBinding* binding = vrBindingLinearSearch(reflection, target_id);

//             if (!binding) {i += count; continue;}

//             if (decoration == DecorationBinding) {
//                 uint32_t binding_index = words[i + 3];
//                 binding->binding = binding_index;
//             } else if (decoration == DecorationDescriptorSet) {
//                 uint32_t set_index = words[i + 3];
//                 binding->set = set_index;
//             } else if (decoration == DecorationBlock || decoration == DecorationBufferBlock) {
                
//                 if (binding->storage_class == StorageClassUniform) {
//                     if (decoration == DecorationBlock) {
//                         binding->descriptor_type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
//                     } else if (decoration == DecorationBufferBlock) {
//                         binding->descriptor_type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
//                     }
//                 } else if (binding->storage_class == StorageClassStorageBuffer) {
//                     binding->descriptor_type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
//                 }
//             }
//         }
        
//         i += count;
//     }
// }

// VrReflection vrCreateReflection(const uint32_t* words, uint32_t word_count) {
//     VrReflection reflection = {0};
//     if (!words || !word_count)  return reflection;
//     if (words[0] != 0x07230203) return reflection;

//     vrFindEntryPoint     (&reflection, words, word_count);
//     vrCollectIds         (&reflection, words, word_count);
//     vrCollectDecorations (&reflection, words, word_count);

//     return reflection;
// }

// void vrDestroyReflection(VrReflection* reflection) {
//     if (!reflection) return;
//     if (reflection->bindings) free(reflection->bindings);
//     *reflection = (VrReflection){0};
// }




// -------------------------------------------------------------





// typedef enum {
//     OpName                = 5,
//     OpMemberName          = 6,
//     OpString              = 7,
//     OpEntryPoint          = 15,
//     VrTypePointer         = 32,
//     VrTypeForwardPointer  = 39,
//     OpVariable            = 59,
//     OpDecorate            = 71,
//     OpDecorationGroup     = 73,
//     OpGroupDecorate       = 74,
//     OpGroupMemberDecorate = 75,
//     OpDecorateId          = 332,
// } SpvOp;

// typedef enum {
//     DecorationBufferBlock   = 3,
//     DecorationArrayStride   = 6,
//     DecorationBuiltIn       = 11,
//     DecorationIndex         = 32,
//     DecorationBinding       = 33,
//     DecorationDescriptorSet = 34,
// } SpvDecoration;

// typedef enum {
//     StorageClassUniformConstant = 0,
//     StorageClassInput           = 1,
//     StorageClassUniform         = 2,
//     StorageClassOutput          = 3,
//     StorageClassWorkgroup       = 4,
//     StorageClassCrossWorkgroup  = 5,
//     StorageClassPrivate         = 6,
//     StorageClassFunction        = 7,
//     StorageClassGeneric         = 8,
//     StorageClassPushConstant    = 9,
//     StorageClassAtomicCounter   = 10,
//     StorageClassImage           = 11,
//     StorageClassStorageBuffer   = 12,
// } SpvStorageClass;

// static inline int _spv_reflection_cmp(const void* a, const void* b) {
//     const SpvReflection* spv_a = (const SpvReflection*)a;
//     const SpvReflection* spv_b = (const SpvReflection*)b;

//     if (spv_a->descriptor_set == spv_b->descriptor_set) {
//         return 0;
//     } else if (spv_a->descriptor_set > spv_b->descriptor_set) {
//         return 1;
//     } else {
//         return -1;
//     }
// }

// static inline SpvReflection* reflect_shader(const uint32_t* words, uint32_t word_count, uint32_t* reflection_count) {
//     SpvReflection* reflections = NULL;
//     *reflection_count = 0;

//     // --- Collect Variables ---
//     for (uint32_t i = 5; i < word_count;) {
//         uint16_t count   = words[i] >> 16;
//         uint16_t op_code = words[i] & 0xFFFF;

//         if (op_code == OpVariable) {
//             uint32_t target        = words[i + 2];
//             uint32_t storage_class = words[i + 3];

//             bool keep_var = false;

//             switch (storage_class) {
//                 case StorageClassUniform:
//                 case StorageClassUniformConstant:
//                 case StorageClassStorageBuffer:
//                     {keep_var = true;  break;}
//                 default:
//                     {keep_var = false; break;}
//             }

//             if (keep_var) {
//                 reflections = realloc(reflections, ++(*reflection_count) * sizeof(SpvReflection));

//                 reflections[*reflection_count - 1] = (SpvReflection){
//                     .id               = target,
//                     .storage_class    = storage_class,
//                     .binding          = UINT32_MAX,
//                     .descriptor_set   = UINT32_MAX,
//                     .has_buffer_block = false,
//                 };
//             }
//         }

//         i += count;
//     }

//     // --- Use OpDecorate with found variables ---
//     for (uint32_t i = 5; i < word_count;) {
//         uint16_t count   = words[i] >> 16;
//         uint16_t op_code = words[i] & 0xFFFF;

//         if (op_code == OpDecorate) {
//             bool optional_value = (count > 3);
//             uint32_t target     = words[i + 1];
//             uint32_t decoration = words[i + 2];
//             uint32_t optional   = (optional_value ? words[i + 3] : UINT32_MAX);

//             // Linear search lookup
//             uint32_t arr_index = UINT32_MAX;
//             for (uint32_t j = 0; j < *reflection_count; ++j)
//                 if (reflections[j].id == target)
//                     arr_index = j;
            
//             if (arr_index != UINT32_MAX) {
//                 SpvReflection* reflection = &reflections[arr_index];

//                 switch (decoration) {
//                     case DecorationBinding:       {reflection->binding          = optional; break;}
//                     case DecorationDescriptorSet: {reflection->descriptor_set   = optional; break;}
//                     case DecorationBufferBlock:   {reflection->has_buffer_block = true;     break;}
//                 }
//             }
//         }
        
//         i += count;
//     }

//     qsort(reflections, *reflection_count, sizeof(SpvReflection), _spv_reflection_cmp);

//     return reflections;
// }
