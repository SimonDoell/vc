#include <stdint.h>
#include <stdbool.h>

#ifndef BUILDER_H
#define BUILDER_H

typedef struct VbBuilder* VbBuilder;

typedef struct {
    uint32_t* words;
    uint32_t count;
} VbBytecode;

typedef enum {
    VB_KIND_BUFFER,      // VbType is the type of the buffer array
    VB_KIND_VARIABLE,    // OpVariable: needs OpLoad / OpStore
    VB_KIND_CONSTANT,    // OpConstant
    VB_KIND_FUNCTION,    // OpFunction
    VB_KIND_POINTER,     // OpTypePointer pointing to VbType
} VbKind;

typedef enum {
    VB_TYPE_VOID,
    VB_TYPE_FLOAT,
    VB_TYPE_UINT,

    VB_TYPE_COUNT,
} VbType;

typedef struct {
    uint32_t result_id;
    VbType type;
    VbKind kind;
    VbBuilder builder;
} VbValue;

typedef struct {VbValue value;} VbUint;
typedef struct {VbValue value;} VbFloat;
typedef struct {VbValue value;} VbFunction;
typedef struct {VbValue value;} VbEntryPoint;

VbBuilder vbCreateBuilder(void);
VbBytecode vbGetBuilderBytecode(VbBuilder builder); // Also frees VbBuilder

VbFunction vbCreateFunction(VbBuilder builder, VbType function_return_type);
VbValue vbFunctionAddParameter(VbFunction function, VbType type);
void vbEndFunction(VbFunction function);

VbEntryPoint vbCreateEntryPoint(VbBuilder builder, const char* name, uint32_t x, uint32_t y, uint32_t z);
void vbEndEntryPoint(VbEntryPoint entry_point);

#endif