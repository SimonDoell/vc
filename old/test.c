// typedef enum {
//     OpDecorate          = 71, // DescriptorSet, Binding, Block
//     OpMemberDecorate    = 72, // Buffer member layout
//     OpTypePointer       = 32, // Pointer and storage classs
//     OpTypeStruct        = 30, // Buffer structures
//     OpTypeArray         = 28, // Descriptor arrays
//     OpTypeRuntimeArray  = 29, // Runtime descriptor arrays
//     OpTypeImage         = 25, // Image descriptors
//     OpTypeSampler       = 26, // Samplers
//     OpTypeSampledImage  = 27, // Combined image samplers
//     OpTypeInt           = 21, // Integer types
//     OpTypeFloat         = 22, // Float types
//     OpConstant          = 43, // Array lengths
//     OpVariable          = 59, // Global resources
//     OpEntryPoint        = 15, // Shader stage
// } OpCodes;

/*
 * 2.3 – Physical Layout of a SPIR-V Module and Instruction
 * 2.4 – Logical Layout of a Module
 * 2.8 – Types and Variables
 * 3.2 – Binary Form enumerants
 * 3.3 – Instructions
 * 
 * %resource = OpVariable %pointerType StorageBuffer
 * 
 * %pointerType = OpTypePointer StorageBuffer %structType
 * 
 * OpDecorate %resource DescriptorSet 0
 * OpDecorate %resource Binding 2
 * 
 * SPIR-V storage class      Additional type information     Vulkan descriptor
 * Uniform (2)               Struct with Block               VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER
 * StorageBuffer (12)        Struct                          VK_DESCRIPTOR_TYPE_STORAGE_BUFFER
 * UniformConstant (0)       OpTypeSampler                   VK_DESCRIPTOR_TYPE_SAMPLER
 * UniformConstant (0)       OpTypeSampledImage              VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER
 * UniformConstant (0)       OpTypeImage, Sampled = 1        VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE
 * UniformConstant (0)       OpTypeImage, Sampled = 2        VK_DESCRIPTOR_TYPE_STORAGE_IMAGE
 * 
 * 
 * #version 450
 
 in vec4 color1;
 in vec4 multiplier;
 noperspective in vec4 color2;
 out vec4 color;
 
 struct S {
     bool b;
     vec4 v[5];
     int i;
 };
 
 uniform blockName {
     S s;
     bool cond;
 };
 
 void main()
 {
     vec4 scale = vec4(1.0, 1.0, 2.0, 1.0);
 
     if (cond)
         color = color1 + s.v[2];
     else
         color = sqrt(color2) * scale;
 
     for (int i = 0; i < 4; ++i)
         color *= multiplier;
 }


 ; Magic:     0x07230203 (SPIR-V)
 ; Version:   0x00010000 (Version: 1.0.0)
 ; Generator: 0x00080001 (Khronos Glslang Reference Front End; 1)
 ; Bound:     63
 ; Schema:    0
 
                OpCapability Shader
           %1 = OpExtInstImport "GLSL.std.450"
                OpMemoryModel Logical GLSL450
                OpEntryPoint Fragment %4 "main" %31 %33 %42 %57
                OpExecutionMode %4 OriginLowerLeft
 
 ; Debug information
                OpSource GLSL 450
                OpName %4 "main"
                OpName %9 "scale"
                OpName %17 "S"
                OpMemberName %17 0 "b"
                OpMemberName %17 1 "v"
                OpMemberName %17 2 "i"
                OpName %18 "blockName"
                OpMemberName %18 0 "s"
                OpMemberName %18 1 "cond"
                OpName %20 ""
                OpName %31 "color"
                OpName %33 "color1"
                OpName %42 "color2"
                OpName %48 "i"
                OpName %57 "multiplier"
 
 ; Annotations (non-debug)
                OpDecorate %15 ArrayStride 16
                OpMemberDecorate %17 0 Offset 0
                OpMemberDecorate %17 1 Offset 16
                OpMemberDecorate %17 2 Offset 96
                OpMemberDecorate %18 0 Offset 0
                OpMemberDecorate %18 1 Offset 112
                OpDecorate %18 Block
                OpDecorate %20 DescriptorSet 0
                OpDecorate %42 NoPerspective
 
 ; All types, variables, and constants
           %2 = OpTypeVoid
           %3 = OpTypeFunction %2                      ; void ()
           %6 = OpTypeFloat 32                         ; 32-bit float
           %7 = OpTypeVector %6 4                      ; vec4
           %8 = OpTypePointer Function %7              ; function-local vec4*
          %10 = OpConstant %6 1
          %11 = OpConstant %6 2
          %12 = OpConstantComposite %7 %10 %10 %11 %10 ; vec4(1.0, 1.0, 2.0, 1.0)
          %13 = OpTypeInt 32 0                         ; 32-bit int, sign-less
          %14 = OpConstant %13 5
          %15 = OpTypeArray %7 %14
          %16 = OpTypeInt 32 1
          %17 = OpTypeStruct %13 %15 %16
          %18 = OpTypeStruct %17 %13
          %19 = OpTypePointer Uniform %18
          %20 = OpVariable %19 Uniform
          %21 = OpConstant %16 1
          %22 = OpTypePointer Uniform %13
          %25 = OpTypeBool
          %26 = OpConstant %13 0
          %30 = OpTypePointer Output %7
          %31 = OpVariable %30 Output
          %32 = OpTypePointer Input %7
          %33 = OpVariable %32 Input
          %35 = OpConstant %16 0
          %36 = OpConstant %16 2
          %37 = OpTypePointer Uniform %7
          %42 = OpVariable %32 Input
          %47 = OpTypePointer Function %16
          %55 = OpConstant %16 4
          %57 = OpVariable %32 Input
 
 ; All functions
           %4 = OpFunction %2 None %3                  ; main()
           %5 = OpLabel
           %9 = OpVariable %8 Function
          %48 = OpVariable %47 Function
                OpStore %9 %12
          %23 = OpAccessChain %22 %20 %21              ; location of cond
          %24 = OpLoad %13 %23                         ; load 32-bit int from cond
          %27 = OpINotEqual %25 %24 %26                ; convert to bool
                OpSelectionMerge %29 None              ; structured if
                OpBranchConditional %27 %28 %41        ; if cond
          %28 = OpLabel                                ; then
          %34 = OpLoad %7 %33
          %38 = OpAccessChain %37 %20 %35 %21 %36      ; s.v[2]
          %39 = OpLoad %7 %38
          %40 = OpFAdd %7 %34 %39
                OpStore %31 %40
                OpBranch %29
          %41 = OpLabel                                ; else
          %43 = OpLoad %7 %42
          %44 = OpExtInst %7 %1 Sqrt %43               ; extended instruction sqrt
          %45 = OpLoad %7 %9
          %46 = OpFMul %7 %44 %45
                OpStore %31 %46
                OpBranch %29
          %29 = OpLabel                                ; endif
                OpStore %48 %35
                OpBranch %49
          %49 = OpLabel
                OpLoopMerge %51 %52 None               ; structured loop
                OpBranch %53
          %53 = OpLabel
          %54 = OpLoad %16 %48
          %56 = OpSLessThan %25 %54 %55                ; i < 4 ?
                OpBranchConditional %56 %50 %51        ; body or break
          %50 = OpLabel                                ; body
          %58 = OpLoad %7 %57
          %59 = OpLoad %7 %31
          %60 = OpFMul %7 %59 %58
                OpStore %31 %60
                OpBranch %52
          %52 = OpLabel                                ; continue target
          %61 = OpLoad %16 %48
          %62 = OpIAdd %16 %61 %21                     ; ++i
                OpStore %48 %62
                OpBranch %49                           ; loop back
          %51 = OpLabel                                ; loop merge point
                OpReturn
                OpFunctionEnd
 */

// #define countof(arr) (sizeof(arr)/sizeof(arr[0]))

// static inline uint32_t* spv_to_words(unsigned char* bytes, unsigned int byte_length, uint32_t* length_out) {
//     if (!bytes || !byte_length || !length_out || byte_length % 4 != 0) return NULL;

//     *length_out = byte_length / 4;
    
//     uint32_t* buffer = malloc(*length_out * sizeof(uint32_t));
    
//     for (uint32_t i = 0; i < *length_out; ++i) {
//         buffer[i] = (
//             ((uint32_t)bytes[i * 4 + 0] <<  0) |
//             ((uint32_t)bytes[i * 4 + 1] <<  8) |
//             ((uint32_t)bytes[i * 4 + 2] << 16) |
//             ((uint32_t)bytes[i * 4 + 3] << 24)
//         );
//     }

//     return buffer;
// }

// static inline void print_spv_sets(uint32_t* words, uint32_t length) {
//     if (!words || !length) return;

//     if (words[0] != 0x07230203) {
//         printf("SPIR-V has wrong magic number!");
//         return;
//     }

//     printf("Version: %x\n", words[1]);
//     printf("Generator magic number: %x\n", words[2]);
//     printf("Bound: %x\n", words[3]);

//     for (uint32_t i = 5; i < length;) {
//         uint32_t instruction = words[i];

//         uint32_t word_count    = instruction >> 16;
//         uint32_t op_code       = instruction & 0xFFFF;
//         uint32_t payload_count = word_count - 1;

//         uint32_t* payload = &words[i + 1];

//         switch (op_code) {
//             case OpEntryPoint: {
//                 printf("Entry point:\n  ");
//                 for (uint32_t j = 0; j < payload_count; ++j)
//                     printf("%x ", payload[j]);
//                 printf("\n");
//                 break;
//             }
//             case OpDecorate: {
//                 printf("Decorating Operation:\n  ");
//                 for (uint32_t j = 0; j < payload_count; ++j)
//                     printf("%x ", payload[j]);
//                 printf("\n");
//                 break;
//             }
//             default: printf("Skipped op code: %i (count: %i)\n", op_code, word_count); break;
//         }

//         i += word_count;
//     }
// }

// int main(void) {
//     uint32_t length;
//     uint32_t* words = spv_to_words(shader_main, shader_main_len, &length);

//     print_spv_sets(words, length);

//     free(words);
//     return 0;
// }