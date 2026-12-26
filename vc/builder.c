#include "builder.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include "spirv.h"
#include <vulkan/vulkan_core.h>

typedef struct {
    uint32_t* words;
    uint32_t count;
    uint32_t cap;
} VbStream;

static inline void vbDestroyStream(VbStream* stream) {
    if (!stream) return;
    free(stream->words);
    *stream = (VbStream){0};
}

static inline void vbStreamPushWord(VbStream* stream, uint32_t word) {
    if (!stream) return;
    if (stream->count >= stream->cap) {
        stream->cap   = (stream->cap == 0 ? 4 : stream->cap * 2);
        stream->words = realloc(stream->words, stream->cap * sizeof(uint32_t));
    }
    stream->words[stream->count++] = word;
}

static inline uint32_t vbStreamCreateOp(uint32_t op_code, uint32_t count) {
    return (count << 16) | (op_code & 0xFFFF);
}

static inline void vbStreamPushOp(VbStream* stream, uint32_t op_code, uint32_t count) {
    if (!stream) return;
    vbStreamPushWord(stream, vbStreamCreateOp(op_code, count));
}

static inline void vbOpIncrementCount(uint32_t* word) {
    if (!word) return;
    const uint32_t op_code = *word & 0xFFFF;
    const uint32_t count   = *word >> 16;
    *word = vbStreamCreateOp(op_code, count + 1);
}

static inline uint32_t vbStringWordCount(const char* string) {
    const uint32_t len = (uint32_t)strlen(string);
    return (len + 4) / 4;
}

#define MIN(a, b) ((a) < (b) ? (a) : (b))

static inline void vbStreamPushString(VbStream* stream, const char* string) {
    if (!stream || !string) return;

    const uint32_t chars      = (uint32_t)strlen(string);
    const uint32_t word_count = vbStringWordCount(string);

    for (uint32_t i = 0; i < word_count; ++i) {
        uint32_t string_word = 0;

        for (uint32_t c = i * 4; c < MIN(chars, (i + 1) * 4); ++c)
            string_word |= (uint32_t)(unsigned char)string[c] << ((c % 4) * 8);
        
        vbStreamPushWord(stream, string_word);
    }
}

static inline void vbStreamConcat(VbStream* dest, VbStream* concat) {
    if (!dest || !concat) return;

    for (uint32_t i = 0; i < concat->count; ++i)
        vbStreamPushWord(dest, concat->words[i]);
}

void vbBytecodeDumpToFile(VbBytecode* bytecode, const char* filename) {
    if (!bytecode) return;
    FILE* f = fopen(filename, "wb");
    fwrite(bytecode->words, 1, bytecode->count * sizeof(uint32_t), f);
    fclose(f);
}

struct VbBuilder {
    VbStream header,
             capabilities,
             extensions,
             imports,
             memory_model,
             entry_points,
             execution_mode,
             annotations,
             types,
             globals,
             functions;

    VbStream function_header,
             function_type,
             function_parameters,
             function_body;

    // Metadata for debugging
    bool function_scope_open;
};

static inline uint32_t vbBuilderAllocId(VbBuilder builder) {
    if (!builder) return UINT32_MAX;
    return builder->header.words[3]++;
}

VbBuilder vbCreateBuilder(void) {
    VbBuilder builder = malloc(sizeof(struct VbBuilder));
    *builder = (struct VbBuilder){0};

    vbStreamPushWord(&builder->header, 0x07230203); // Magic
    vbStreamPushWord(&builder->header, 0x00010000); // Spir-V Version number
    vbStreamPushWord(&builder->header, 0xdead4242); // generator magic number - important DO NOT REMOVE OR TOUCH !!!
    vbStreamPushWord(&builder->header, 0x00000001); // id bound, where: 0 < id < bound
    vbStreamPushWord(&builder->header, 0x00000000); // 0 byte reserved for instruction schema

    vbStreamPushOp  (&builder->capabilities, SpvOpCapability, 2);
    vbStreamPushWord(&builder->capabilities, SpvCapabilityShader);

    vbStreamPushOp    (&builder->imports, SpvOpExtInstImport, 2 + vbStringWordCount("GLSL.std.450"));
    vbStreamPushWord  (&builder->imports, vbBuilderAllocId(builder));
    vbStreamPushString(&builder->imports, "GLSL.std.450");

    vbStreamPushOp  (&builder->memory_model, SpvOpMemoryModel, 3);
    vbStreamPushWord(&builder->memory_model, SpvAddressingModelLogical);
    vbStreamPushWord(&builder->memory_model, SpvMemoryModelGLSL450);
    
    return builder;
}

VbBytecode vbBuilderGetBytecode(VbBuilder builder) {
    VbStream result = {0};

    vbStreamConcat(&result, &builder->header);
    vbStreamConcat(&result, &builder->capabilities);
    vbStreamConcat(&result, &builder->extensions);
    vbStreamConcat(&result, &builder->imports);
    vbStreamConcat(&result, &builder->memory_model);
    vbStreamConcat(&result, &builder->entry_points);
    vbStreamConcat(&result, &builder->execution_mode);
    vbStreamConcat(&result, &builder->annotations);
    vbStreamConcat(&result, &builder->types);
    vbStreamConcat(&result, &builder->globals);
    vbStreamConcat(&result, &builder->functions);

    vbDestroyStream(&builder->header);
    vbDestroyStream(&builder->capabilities);
    vbDestroyStream(&builder->extensions);
    vbDestroyStream(&builder->imports);
    vbDestroyStream(&builder->memory_model);
    vbDestroyStream(&builder->entry_points);
    vbDestroyStream(&builder->execution_mode);
    vbDestroyStream(&builder->annotations);
    vbDestroyStream(&builder->types);
    vbDestroyStream(&builder->globals);
    vbDestroyStream(&builder->functions);

    vbDestroyStream(&builder->function_header);
    vbDestroyStream(&builder->function_parameters);
    vbDestroyStream(&builder->function_type);
    vbDestroyStream(&builder->function_body);

    free(builder);
    
    return (VbBytecode){
        .words = result.words,
        .count = result.count,
    };
}

static inline uint32_t vbFindTypeId(VbBuilder builder, uint32_t type_op_code, uint32_t operand_count, uint32_t* operands) {
    for (uint32_t i = 0; i < builder->types.count;) {
        uint32_t count = builder->types.words[i] >> 16;
        uint32_t op    = builder->types.words[i] & 0xFFFF;

        if (type_op_code == op && count - 2 == operand_count) {
            bool match = true;
            for (uint32_t j = 0; j < operand_count; ++j) {
                if (builder->types.words[i + 2 + j] != operands[j]) {
                    match = false;
                    break;
                }
            }

            if (match)
                return builder->types.words[i + 1]; // result id comes after type definition
        }

        i += count;
    }

    return 0; // 0 cannot be a type id
}

static inline uint32_t vbCreateType(VbBuilder builder, uint32_t type_op_code, uint32_t operand_count, uint32_t* operands) {
    const uint32_t type_result_id = vbBuilderAllocId(builder);

    vbStreamPushOp  (&builder->types, type_op_code, 2 + operand_count);
    vbStreamPushWord(&builder->types, type_result_id);
    for (uint32_t i = 0; i < operand_count; ++i)
        vbStreamPushWord(&builder->types, operands[i]);
    
    return type_result_id;
}

static inline VbType vbRetrieveType(VbBuilder builder, uint32_t type_op_code, uint32_t operand_count, uint32_t* operands, bool unique /*if true, always creates the type*/) {
    if (!unique) {
        const uint32_t type_id = vbFindTypeId(builder, type_op_code, operand_count, operands);
        if (type_id)
            return (VbType){.id = type_id};
    }
    return (VbType){.id = vbCreateType(builder, type_op_code, operand_count, operands)};
}

VbType vbTypeVoid(VbBuilder builder)  {return vbRetrieveType(builder, SpvOpTypeVoid,  0, NULL, false);}
VbType vbTypeInt(VbBuilder builder)   {return vbRetrieveType(builder, SpvOpTypeInt,   2, (uint32_t[]){32, 0}, false);}
VbType vbTypeUint(VbBuilder builder)  {return vbRetrieveType(builder, SpvOpTypeInt,   2, (uint32_t[]){32, 1}, false);}
VbType vbTypeBool(VbBuilder builder)  {return vbRetrieveType(builder, SpvOpTypeBool,  0, NULL, false);}
VbType vbTypeFloat(VbBuilder builder) {return vbRetrieveType(builder, SpvOpTypeFloat, 1, (uint32_t[]){32}, false);}

static inline VbType vbTypePointer(VbBuilder builder, VbType pointee_type, SpvStorageClass storage_class, bool unique) {
    return vbRetrieveType(builder, SpvOpTypePointer, 2, (uint32_t[]){storage_class, pointee_type.id}, unique);
}

static inline VbType vbTypeRuntimeArray(VbBuilder builder, VbType type, bool unique) {
    return vbRetrieveType(builder, SpvOpTypeRuntimeArray, 1, (uint32_t[]){type.id}, unique);
}

static inline VbType vbTypeStruct(VbBuilder builder, VbType member, bool unique, bool generate_offset_decorations) {
    VbType struct_type = vbRetrieveType(builder, SpvOpTypeStruct, 1, (uint32_t[]){member.id}, unique);
    if (generate_offset_decorations) {
        vbStreamPushOp  (&builder->annotations, SpvOpMemberDecorate, 5);
        vbStreamPushWord(&builder->annotations, struct_type.id);
        vbStreamPushWord(&builder->annotations, 0);
        vbStreamPushWord(&builder->annotations, SpvDecorationOffset);
        vbStreamPushWord(&builder->annotations, 0);
    }
    return struct_type;
}

VbBuffer vbBindBuffer(VbBuilder builder, uint32_t set, uint32_t binding, VbType array_type) {
    VbType member       = vbTypeRuntimeArray(builder, array_type, false);
    VbType struct_type   = vbTypeStruct(builder, member, true, true);
    VbType pointer_type  = vbTypePointer(builder, struct_type, SpvStorageClassUniform, false);

    const uint32_t buffer_result_id = vbBuilderAllocId(builder);
    
    vbStreamPushOp  (&builder->globals, SpvOpVariable, 4);
    vbStreamPushWord(&builder->globals, pointer_type.id);
    vbStreamPushWord(&builder->globals, buffer_result_id);
    vbStreamPushWord(&builder->globals, SpvStorageClassUniform);

    vbStreamPushOp  (&builder->annotations, SpvOpDecorate, 3);
    vbStreamPushWord(&builder->annotations, struct_type.id);
    vbStreamPushWord(&builder->annotations, SpvDecorationBufferBlock);

    vbStreamPushOp  (&builder->annotations, SpvOpDecorate, 4);
    vbStreamPushWord(&builder->annotations, buffer_result_id);
    vbStreamPushWord(&builder->annotations, SpvDecorationDescriptorSet);
    vbStreamPushWord(&builder->annotations, set);
    
    vbStreamPushOp  (&builder->annotations, SpvOpDecorate, 4);
    vbStreamPushWord(&builder->annotations, buffer_result_id);
    vbStreamPushWord(&builder->annotations, SpvDecorationBinding);
    vbStreamPushWord(&builder->annotations, binding);

    /*
     * [13] OpDecorate %17 ArrayStride 4
     * [14] OpDecorate %18 BufferBlock
     * [15] OpMemberDecorate %18 0 Offset 0
     * [16] OpDecorate %20 Binding 0
     * [17] OpDecorate %20 DescriptorSet 0
     * [18] OpDecorate %35 BuiltIn WorkgroupSize
     */
    
    return (VbBuffer){.id = buffer_result_id};
}

VbFunction vbCreateFunction(VbBuilder builder, VbType function_return_type) {
    if (builder->function_scope_open)
        printf("Function scope already open!\n");

    builder->function_scope_open = true;
    
    const uint32_t function_type_id = vbBuilderAllocId(builder);
    const uint32_t function_id      = vbBuilderAllocId(builder);

    vbStreamPushOp  (&builder->function_type, SpvOpTypeFunction, 3);
    vbStreamPushWord(&builder->function_type, function_type_id);
    vbStreamPushWord(&builder->function_type, function_return_type.id);

    vbStreamPushOp  (&builder->function_header, SpvOpFunction, 5);
    vbStreamPushWord(&builder->function_header, function_return_type.id);
    vbStreamPushWord(&builder->function_header, function_id);
    vbStreamPushWord(&builder->function_header, SpvFunctionControlMaskNone);
    vbStreamPushWord(&builder->function_header, function_type_id);

    vbStreamPushOp  (&builder->function_body, SpvOpLabel, 2);
    vbStreamPushWord(&builder->function_body, vbBuilderAllocId(builder));

    return (VbFunction){.id = function_id, .return_type_id = function_return_type.id};
}

VbValue vbFunctionAddParameter(VbBuilder builder, VbType type) {
    if (!builder->function_scope_open) 
        printf("Function scope not open!\n");

    const uint32_t value_result_id = vbBuilderAllocId(builder);
    
    vbStreamPushOp  (&builder->function_parameters, SpvOpFunctionParameter, 3);
    vbStreamPushWord(&builder->function_parameters, type.id);
    vbStreamPushWord(&builder->function_parameters, value_result_id);

    vbOpIncrementCount(&builder->function_type.words[0]);
    vbStreamPushWord  (&builder->function_type, type.id);
    
    return (VbValue){.id = value_result_id};
}

void vbFunctionReturnValue(VbBuilder builder, VbFunction function, VbValue value) {
    if (!builder) return;
    vbStreamPushOp  (&builder->function_body, SpvOpReturnValue, 2);
    vbStreamPushWord(&builder->function_body, value.id);
}

void vbEndFunction(VbBuilder builder, VbFunction function) {
    if (!builder) return;
    (void)function;

    builder->function_scope_open = false;

    if (function.return_type_id == vbTypeVoid(builder).id)
        vbStreamPushOp(&builder->function_body, SpvOpReturn, 1);

    vbStreamPushOp(&builder->function_body, SpvOpFunctionEnd, 1);

    vbStreamConcat(&builder->types,     &builder->function_type);
    vbStreamConcat(&builder->functions, &builder->function_header);
    vbStreamConcat(&builder->functions, &builder->function_parameters);
    vbStreamConcat(&builder->functions, &builder->function_body);

    vbDestroyStream(&builder->function_header);
    vbDestroyStream(&builder->function_type);
    vbDestroyStream(&builder->function_parameters);
    vbDestroyStream(&builder->function_body);
}

VbEntryPoint vbCreateEntryPoint(VbBuilder builder, const char* name, uint32_t x, uint32_t y, uint32_t z) {
    VbFunction function = vbCreateFunction(builder, vbTypeVoid(builder));

    vbStreamPushOp    (&builder->entry_points, SpvOpEntryPoint, 3 + vbStringWordCount(name));
    vbStreamPushWord  (&builder->entry_points, SpvExecutionModelGLCompute);
    vbStreamPushWord  (&builder->entry_points, function.id);
    vbStreamPushString(&builder->entry_points, name);

    vbStreamPushOp  (&builder->execution_mode, SpvOpExecutionMode, 6);
    vbStreamPushWord(&builder->execution_mode, function.id);
    vbStreamPushWord(&builder->execution_mode, SpvExecutionModeLocalSize);
    vbStreamPushWord(&builder->execution_mode, x);
    vbStreamPushWord(&builder->execution_mode, y);
    vbStreamPushWord(&builder->execution_mode, z);
    
    return (VbEntryPoint){.function = function};
}

void vbEndEntryPoint(VbBuilder builder, VbEntryPoint entry_point) {
    vbEndFunction(builder, entry_point.function);
}