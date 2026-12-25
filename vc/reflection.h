#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>

#ifndef REFLECTION_H
#define REFLECTION_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t x, y, z;
} VrWorkgroupSize;

typedef struct {
    bool block;
    uint32_t set;
    uint32_t binding;
} VrNodeDecoration;

typedef struct {
    uint32_t op;
    uint32_t type_id;
    uint32_t result_id;
    uint32_t result_type_id;
    uint32_t storage_class;

    const char* name;
    VrNodeDecoration decorations;
} VrNode;

typedef struct {
    uint32_t offset;
    uint32_t size;
    uint32_t type_id;
    char name[256];
} VrPushConstant;

typedef struct {
    char entry_point[256];
    VrWorkgroupSize workgroup_size;

    VrNode* nodes;
    uint32_t node_count;

    VrPushConstant* push_constants;
    uint32_t push_constant_count;
} VrReflection;

VrReflection vrCreateReflection(const uint32_t* words, uint32_t word_count);
void vrDestroyReflection(VrReflection* reflection);

#ifdef __cplusplus
}
#endif

#endif // REFLECTION_H