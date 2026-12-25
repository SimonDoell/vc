#include "builder.h"
#include "spirv.h"
#include <string.h>
#include <stdlib.h>
#include <assert.h>

typedef struct {
    uint32_t* words;
    uint32_t count;
    uint32_t cap;
} VbStream;

struct VbBuilder {
    VbStream header,                  // magic, version, ...
             capabilities,            // OpCapability
             extensions,              // OpExtension
             imports,                 // OpExtInstImport
             memory_model,            // OpMemoryModel
             entry_points,            // OpEntryPoint
             execution_modes,         // OpExecutionMode / OpExecutionModeId
             annotations,             // OpDecorate / OpMemberDecorate
             globals,                 // OpTypeXXX / OpVariable / OpConstant / OpTypePointer
             functions;               // OpFunction / OpFunctionParameter / OpFunctionEnd
    
    VbStream function_header,         // OpFunction
             function_type,           // OpFunctionType + all ids that are being added as parameters
             function_parameters,     // OpFunctionParameter calls to create the parameters as local variables
             function_body;           // body of the function

    uint32_t type_ids[VB_TYPE_COUNT];

    // Debug metadata:
    bool function_scope_open;
};

static inline void vbStreamPushWord(VbStream* stream, uint32_t word) {
    if (!stream) return;
    if (stream->count >= stream->cap) {
        stream->cap   = (stream->cap == 0 ? 4 : stream->cap * 2);
        stream->words = realloc(stream->words, stream->cap * sizeof(uint32_t));
    }
    stream->words[stream->count++] = word;
}

static inline uint32_t vbCreateOp(uint32_t op_code, uint32_t count) {
    return (count << 16) | (op_code & 0xFFFF);
}

static inline void vbIncrementWordCount(uint32_t* word) {
    const uint32_t op    = *word & 0xFFFF;
    const uint32_t count = *word >> 16;
    *word = vbCreateOp(op, count + 1);
}

static inline void vbStreamPushOp(VbStream* stream, uint32_t op_code, uint32_t count) {
    vbStreamPushWord(stream, vbCreateOp(op_code, count));
}

static inline uint32_t vbStreamStringWordCount(const char* string) {
    if (!string) return UINT32_MAX;
    const uint32_t n = (uint32_t)strlen(string);
    return (n + 4) / 4;
}

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

static inline void vbStreamPushString(VbStream* stream, const char* string) {
    if (!stream || !string) return;

    const uint32_t chars      = (uint32_t)strlen(string);
    const uint32_t word_count = vbStreamStringWordCount(string);

    for (uint32_t i = 0; i < word_count; ++i) {
        uint32_t string_word = 0;

        for (uint32_t c = i * 4; c < MIN(chars, (i + 1) * 4); ++c)
            string_word |= (uint32_t)(unsigned char)string[c] << ((c % 4) * 8);
        
        vbStreamPushWord(stream, string_word);
    }
}

static inline void vbStreamConcat(VbStream* concat, VbStream* source) {
    if (!concat || !source) return;
    for (uint32_t i = 0; i < source->count; ++i)
        vbStreamPushWord(concat, source->words[i]);
}

static inline void vbStreamShrinkToFit(VbStream* stream) {
    if (!stream) return;
    stream->words = realloc(stream->words, stream->count * sizeof(uint32_t));
    stream->cap   = stream->count;
}

static inline void vbDestroyStream(VbStream* stream) {
    if (!stream) return;
    if (stream->words) free(stream->words);
    *stream = (VbStream){0};
}

static inline uint32_t vbBuilderNextId(VbBuilder builder) {
    if (!builder) return UINT32_MAX;
    return builder->header.words[3]++;
}

static inline uint32_t vbTypeId(VbBuilder builder, VbType type) {
    if (type == VB_TYPE_COUNT) return UINT32_MAX;

    if (builder->type_ids[type] == 0xFFFFFFFF) {
        uint32_t id = vbBuilderNextId(builder);
        
        switch (type) {
            case VB_TYPE_VOID: {
                vbStreamPushOp(&builder->globals, SpvOpTypeVoid, 2);
                vbStreamPushWord(&builder->globals, id);
                break;
            }
            case VB_TYPE_UINT: {
                vbStreamPushOp(&builder->globals, SpvOpTypeInt, 4);
                vbStreamPushWord(&builder->globals, id);
                vbStreamPushWord(&builder->globals, 32); // width
                vbStreamPushWord(&builder->globals, 1);  // signedness
                break;
            }
            case VB_TYPE_FLOAT: {
                vbStreamPushOp(&builder->globals, SpvOpTypeFloat, 3);
                vbStreamPushWord(&builder->globals, id);
                vbStreamPushWord(&builder->globals, 32); // width
            }
            case VB_TYPE_COUNT: {return UINT32_MAX;}
        }

        builder->type_ids[type] = id;
    }

    return builder->type_ids[type];
}

VbBuilder vbCreateBuilder(void) {
    VbBuilder builder = calloc(1, sizeof(struct VbBuilder));

    memset(builder->type_ids, 0xFF, sizeof(builder->type_ids));

    vbStreamPushWord(&builder->header, 0x07230203); // Magic
    vbStreamPushWord(&builder->header, 0x00010000); // Spir-V Version number
    vbStreamPushWord(&builder->header, 0xdead4296); // generator magic number
    vbStreamPushWord(&builder->header, 0x00000001); // id bound, where: 0 < id < bound
    vbStreamPushWord(&builder->header, 0x00000000); // 0 byte reserved for instruction schema

    vbStreamPushOp  (&builder->capabilities, SpvOpCapability, 2);
    vbStreamPushWord(&builder->capabilities, SpvCapabilityShader);

    vbStreamPushOp    (&builder->imports, SpvOpExtInstImport, 2 + vbStreamStringWordCount("GLSL.std.450"));
    vbStreamPushWord  (&builder->imports, vbBuilderNextId(builder));
    vbStreamPushString(&builder->imports, "GLSL.std.450");

    vbStreamPushOp  (&builder->memory_model, SpvOpMemoryModel, 3);
    vbStreamPushWord(&builder->memory_model, SpvAddressingModelLogical);
    vbStreamPushWord(&builder->memory_model, SpvMemoryModelGLSL450);
    
    return builder;
}

VbBytecode vbGetBuilderBytecode(VbBuilder builder) {
    VbStream result = {0};

    vbStreamConcat(&result, &builder->header);
    vbStreamConcat(&result, &builder->capabilities);
    vbStreamConcat(&result, &builder->extensions);
    vbStreamConcat(&result, &builder->imports);
    vbStreamConcat(&result, &builder->memory_model);
    vbStreamConcat(&result, &builder->entry_points);
    vbStreamConcat(&result, &builder->execution_modes);
    vbStreamConcat(&result, &builder->annotations);
    vbStreamConcat(&result, &builder->globals);
    vbStreamConcat(&result, &builder->functions);

    vbDestroyStream(&builder->header);
    vbDestroyStream(&builder->capabilities);
    vbDestroyStream(&builder->extensions);
    vbDestroyStream(&builder->imports);
    vbDestroyStream(&builder->memory_model);
    vbDestroyStream(&builder->entry_points);
    vbDestroyStream(&builder->execution_modes);
    vbDestroyStream(&builder->annotations);
    vbDestroyStream(&builder->globals);
    vbDestroyStream(&builder->functions);

    vbDestroyStream(&builder->function_header);
    vbDestroyStream(&builder->function_parameters);
    vbDestroyStream(&builder->function_type);
    vbDestroyStream(&builder->function_body);
    
    return (VbBytecode){
        .words = result.words,
        .count = result.count,
    };
}

VbFunction vbCreateFunction(VbBuilder builder, VbType function_return_type) {
    assert(!builder->function_scope_open);
    builder->function_scope_open = true;
    uint32_t function_result_id      = vbBuilderNextId(builder);
    uint32_t type_function_result_id = vbBuilderNextId(builder);

    // Create function with OpFunction
    vbStreamPushOp  (&builder->function_header, SpvOpFunction, 5);
    vbStreamPushWord(&builder->function_header, vbTypeId(builder, function_return_type));
    vbStreamPushWord(&builder->function_header, function_result_id);
    vbStreamPushWord(&builder->function_header, SpvFunctionControlMaskNone);
    vbStreamPushWord(&builder->function_header, type_function_result_id);

    // Create OpTypeFunction for the function
    vbStreamPushOp  (&builder->function_type, SpvOpTypeFunction, 3); // will be incrementing as parameters are being added
    vbStreamPushWord(&builder->function_type, type_function_result_id);
    vbStreamPushWord(&builder->function_type, vbTypeId(builder, function_return_type));

    vbStreamPushOp  (&builder->function_body, SpvOpLabel, 2);
    vbStreamPushWord(&builder->function_body, vbBuilderNextId(builder));

    return (VbFunction){
        .value = {
            .result_id = function_result_id,
            .builder   = builder,
            .kind      = VB_KIND_FUNCTION,
            .type      = function_return_type, // not used
        }
    };
}

VbValue vbFunctionAddParameter(VbFunction function, VbType type) {
    VbBuilder builder = function.value.builder;
    assert(builder->function_scope_open);

    const uint32_t result_id = vbBuilderNextId(builder);

    // Add id to OpFunctionType
    vbStreamPushWord(&builder->function_type, vbTypeId(builder, type));
    vbIncrementWordCount(&builder->function_type.words[0]);

    // Add variable to OpFunctionParameter
    vbStreamPushOp  (&builder->function_parameters, SpvOpFunctionParameter, 3);
    vbStreamPushWord(&builder->function_parameters, vbTypeId(builder, type));
    vbStreamPushWord(&builder->function_parameters, result_id);

    return (VbValue){
        .result_id = result_id,
        .builder   = builder,
        .kind      = VB_KIND_VARIABLE,
        .type      = type,
    };
}

void vbEndFunction(VbFunction function) {
    VbBuilder builder = function.value.builder;
    assert(builder->function_scope_open);
    builder->function_scope_open = false;
    
    vbStreamPushOp(&builder->function_body, SpvOpFunctionEnd, 1);

    vbStreamConcat(&builder->functions, &builder->function_header);
    vbStreamConcat(&builder->globals,   &builder->function_type);
    vbStreamConcat(&builder->functions, &builder->function_parameters);
    vbStreamConcat(&builder->functions, &builder->function_body);

    vbDestroyStream(&builder->function_header);
    vbDestroyStream(&builder->function_type);
    vbDestroyStream(&builder->function_parameters);
    vbDestroyStream(&builder->function_body);
}

VbEntryPoint vbCreateEntryPoint(VbBuilder builder, const char* name, uint32_t x, uint32_t y, uint32_t z) {
    assert(builder);
    assert(name);
    assert(x != 0 || y != 0 || z != 0);

    VbFunction function = vbCreateFunction(builder, VB_TYPE_VOID);

    vbStreamPushOp    (&builder->entry_points, SpvOpEntryPoint, 3 + vbStreamStringWordCount(name) + 0 /*count of extra result ids of global variables declared via OpVariable*/);
    vbStreamPushWord  (&builder->entry_points, SpvExecutionModelGLCompute);
    vbStreamPushWord  (&builder->entry_points, function.value.result_id);
    vbStreamPushString(&builder->entry_points, name);
    
    // vbStreamPushString(&builder->entry_points, binding_result_id_0);
    // vbStreamPushString(&builder->entry_points, binding_result_id_1);
    // ...

    // Set local size
    vbStreamPushOp  (&builder->execution_modes, SpvOpExecutionMode, 6);
    vbStreamPushWord(&builder->execution_modes, function.value.result_id);
    vbStreamPushWord(&builder->execution_modes, SpvExecutionModeLocalSize);
    vbStreamPushWord(&builder->execution_modes, x);
    vbStreamPushWord(&builder->execution_modes, y);
    vbStreamPushWord(&builder->execution_modes, z);
    
    return (VbEntryPoint){.value = function.value};
}

void vbEndEntryPoint(VbEntryPoint entry_point) {
    VbBuilder builder = entry_point.value.builder;
    vbStreamPushOp(&builder->function_body, SpvOpReturn, 1);
    vbEndFunction((VbFunction){entry_point.value});
}


// Example:
// ; Magic:     0x07230203 (SPIR-V)
// ; Version:   0x00010000 (Version: 1.0.0)
// ; Generator: 0x00080001 (Khronos Glslang Reference Front End; 1)
// ; Bound:     63
// ; Schema:    0
// 
//                OpCapability Shader
//           %1 = OpExtInstImport "GLSL.std.450"
//                OpMemoryModel Logical GLSL450
//                OpEntryPoint Fragment %4 "main" %31 %33 %42 %57
//                OpExecutionMode %4 OriginLowerLeft
// 
// ; Debug information (can be omitted)
//                OpSource GLSL 450
//                OpName %4 "main"
//                OpName %9 "scale"
//                OpName %17 "S"
//                OpMemberName %17 0 "b"
//                OpMemberName %17 1 "v"
//                OpMemberName %17 2 "i"
//                OpName %18 "blockName"
//                OpMemberName %18 0 "s"
//                OpMemberName %18 1 "cond"
//                OpName %20 ""
//                OpName %31 "color"
//                OpName %33 "color1"
//                OpName %42 "color2"
//                OpName %48 "i"
//                OpName %57 "multiplier"
// 
// ; Annotations (non-debug)
//                OpDecorate %15 ArrayStride 16
//                OpMemberDecorate %17 0 Offset 0
//                OpMemberDecorate %17 1 Offset 16
//                OpMemberDecorate %17 2 Offset 96
//                OpMemberDecorate %18 0 Offset 0
//                OpMemberDecorate %18 1 Offset 112
//                OpDecorate %18 Block
//                OpDecorate %20 DescriptorSet 0
//                OpDecorate %42 NoPerspective
// 
// ; All types, variables, and constants
//           %2 = OpTypeVoid
//           %3 = OpTypeFunction %2                      ; void ()
//           %6 = OpTypeFloat 32                         ; 32-bit float
//           %7 = OpTypeVector %6 4                      ; vec4
//           %8 = OpTypePointer Function %7              ; function-local vec4*
//          %10 = OpConstant %6 1
//          %11 = OpConstant %6 2
//          %12 = OpConstantComposite %7 %10 %10 %11 %10 ; vec4(1.0, 1.0, 2.0, 1.0)
//          %13 = OpTypeInt 32 0                         ; 32-bit int, sign-less
//          %14 = OpConstant %13 5
//          %15 = OpTypeArray %7 %14
//          %16 = OpTypeInt 32 1
//          %17 = OpTypeStruct %13 %15 %16
//          %18 = OpTypeStruct %17 %13
//          %19 = OpTypePointer Uniform %18
//          %20 = OpVariable %19 Uniform
//          %21 = OpConstant %16 1
//          %22 = OpTypePointer Uniform %13
//          %25 = OpTypeBool
//          %26 = OpConstant %13 0
//          %30 = OpTypePointer Output %7
//          %31 = OpVariable %30 Output
//          %32 = OpTypePointer Input %7
//          %33 = OpVariable %32 Input
//          %35 = OpConstant %16 0
//          %36 = OpConstant %16 2
//          %37 = OpTypePointer Uniform %7
//          %42 = OpVariable %32 Input
//          %47 = OpTypePointer Function %16
//          %55 = OpConstant %16 4
//          %57 = OpVariable %32 Input
// 
// ; All functions
//           %4 = OpFunction %2 None %3                  ; main()
//           %5 = OpLabel
//           %9 = OpVariable %8 Function
//          %48 = OpVariable %47 Function
//                OpStore %9 %12
//          %23 = OpAccessChain %22 %20 %21              ; location of cond
//          %24 = OpLoad %13 %23                         ; load 32-bit int from cond
//          %27 = OpINotEqual %25 %24 %26                ; convert to bool
//                OpSelectionMerge %29 None              ; structured if
//                OpBranchConditional %27 %28 %41        ; if cond
//          %28 = OpLabel                                ; then
//          %34 = OpLoad %7 %33
//          %38 = OpAccessChain %37 %20 %35 %21 %36      ; s.v[2]
//          %39 = OpLoad %7 %38
//          %40 = OpFAdd %7 %34 %39
//                OpStore %31 %40
//                OpBranch %29
//          %41 = OpLabel                                ; else
//          %43 = OpLoad %7 %42
//          %44 = OpExtInst %7 %1 Sqrt %43               ; extended instruction sqrt
//          %45 = OpLoad %7 %9
//          %46 = OpFMul %7 %44 %45
//                OpStore %31 %46
//                OpBranch %29
//          %29 = OpLabel                                ; endif
//                OpStore %48 %35
//                OpBranch %49
//          %49 = OpLabel
//                OpLoopMerge %51 %52 None               ; structured loop
//                OpBranch %53
//          %53 = OpLabel
//          %54 = OpLoad %16 %48
//          %56 = OpSLessThan %25 %54 %55                ; i < 4 ?
//                OpBranchConditional %56 %50 %51        ; body or break
//          %50 = OpLabel                                ; body
//          %58 = OpLoad %7 %57
//          %59 = OpLoad %7 %31
//          %60 = OpFMul %7 %59 %58
//                OpStore %31 %60
//                OpBranch %52
//          %52 = OpLabel                                ; continue target
//          %61 = OpLoad %16 %48
//          %62 = OpIAdd %16 %61 %21                     ; ++i
//                OpStore %48 %62
//                OpBranch %49                           ; loop back
//          %51 = OpLabel                                ; loop merge point
//                OpReturn
//                OpFunctionEnd
// 
// 
// 
// 
// Logical Layout of a Module:
// - All OpCapability instructions.
// - Optional OpExtension instructions (extensions to SPIR-V).
// - Optional OpExtInstImport instructions.
// - The single required OpMemoryModel instruction.
// - All entry point declarations, using OpEntryPoint.
// - All execution-mode declarations, using OpExecutionMode or OpExecutionModeId.
// - These debug instructions, which must be grouped in the following order:
// - All OpString, OpSourceExtension, OpSource, and OpSourceContinued, without forward references.
// - All OpName and all OpMemberName.
// - All OpModuleProcessed instructions.
// - All annotation instructions:
// - All decoration instructions.
// - All type declarations (OpTypeXXX instructions), all constant instructions,
//     and all global variable declarations (all OpVariable instructions whose Storage Class is not Function).
//     This is the preferred location for OpUndef instructions, though they can also appear in function bodies.
//     All operands in all these instructions must be declared before being used. Otherwise, they can be in any order.
//     This section is the first section to allow use of:
//       - OpLine and OpNoLine debug information.
//       - Non-semantic instructions with OpExtInst.
//       - All function declarations ("declarations" are functions without a body; there is no forward
//              declaration to a function with a body). A function declaration is as follows.
//       - Function declaration, using OpFunction.
//       - Function parameter declarations, using OpFunctionParameter.
//       - Function end, using OpFunctionEnd.
//       - All function definitions (functions with a body). A function definition is as follows.
//       - Function definition, using OpFunction.
//       - Function parameter declarations, using OpFunctionParameter.
//       - Block ...
//       - Function end, using OpFunctionEnd.

// Within a function definition:
// - A block always starts with an OpLabel instruction. This may be immediately preceded by an OpLine instruction, but the OpLabel is considered as the beginning of the block.
// - A block always ends with a block termination instruction (see validation rules for more detail).
// - All OpVariable instructions in a function must have a Storage Class of Function.
// - All OpVariable instructions in a function must be in the first block in the function. These instructions, together with any intermixed OpLine and OpNoLine instructions, must be the first instructions in that block. (Note the validation rules prevent OpPhi instructions in the first block of a function.)
// - A function definition (starts with OpFunction) can be immediately preceded by an OpLine instruction.
// - Forward references (an operand <id> that appears before the Result <id> defining it) are allowed for:
// - Operands that are an OpFunction. This allows for recursion and early declaration of entry points.
// - Annotation-instruction operands. This is required to fully know everything about a type or variable once it is declared.
// - Labels.
// - OpPhi can contain forward references.
// - OpTypeForwardPointer:
//     - An OpTypeForwardPointer Pointer Type is a forward reference to an OpTypePointer.
//     - Subsequent consumption of an OpTypeForwardPointer Pointer Type can be a forward reference.
// - The list of <id> provided in the OpEntryPoint instruction.
// - OpExecutionModeId.

// In all cases, there is enough type information to enable a single simple pass through a module to transform it. For example,
// function calls have all the type information in the call, phi-functions don’t change type, and labels don’t have type.
// The pointer forward reference allows structures to contain pointers to themselves or to be mutually recursive (through pointers),
// without needing additional type information.