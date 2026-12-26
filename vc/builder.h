#include <stdint.h>

#ifndef BUILDER_H
#define BUILDER_H

typedef struct VbBuilder* VbBuilder;

typedef struct {
    uint32_t* words;
    uint32_t count;
} VbBytecode;

typedef struct {uint32_t id;} VbType;
typedef struct {uint32_t id;} VbValue;
typedef struct {VbValue value;} VbInt;
typedef struct {VbValue value;} VbUint;
typedef struct {VbValue value;} VbBool;
typedef struct {VbValue value;} VbFloat;
typedef struct {uint32_t id;} VbBuffer;
typedef struct {uint32_t id; uint32_t return_type_id;} VbFunction;
typedef struct {VbFunction function;} VbEntryPoint;

VbBuilder vbCreateBuilder(void);
VbBytecode vbBuilderGetBytecode(VbBuilder builder);
void vbBytecodeDumpToFile(VbBytecode* bytecode, const char* filename);

VbType vbTypeVoid (VbBuilder builder);
VbType vbTypeInt  (VbBuilder builder);
VbType vbTypeUint (VbBuilder builder);
VbType vbTypeBool (VbBuilder builder);
VbType vbTypeFloat(VbBuilder builder);

VbBuffer vbBindBuffer(VbBuilder builder, uint32_t set, uint32_t binding, VbType array_type);

VbFunction vbCreateFunction(VbBuilder builder, VbType function_return_type);
VbValue vbFunctionAddParameter(VbBuilder builder, VbType type);
void vbFunctionReturnValue(VbBuilder builder, VbFunction function, VbValue value);
void vbEndFunction(VbBuilder builder, VbFunction function);

VbEntryPoint vbCreateEntryPoint(VbBuilder builder, const char* name, uint32_t x, uint32_t y, uint32_t z);
void vbEndEntryPoint(VbBuilder builder, VbEntryPoint entry_point);

#endif // BUILDER_H