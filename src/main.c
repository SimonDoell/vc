#include <stdio.h>
#include "vc.h"
#include "main.shader"

int main(void) {
    VcContext context = vcContextCreate();
    printf("Chosen device: %s\n", vcContextGetPhysicalDeviceProperties(context)->deviceName);

    VcShader shader = vcShaderCreate(context, shader_main, shader_main_len);

    float values[1024] = {0};
    for (uint32_t i = 0; i < 1024; ++i)
        values[i] = (float)i;
    
    VcBuffer buffer = vcBufferCreate(context, 1024 * sizeof(float));
    vcBufferCopyInto(context, buffer, values);

    VcBufferSet set = vcBufferSetCreate(context, &buffer, 1);

    vcShaderDispatch(context, shader, &set, 1, 4, 1, 1);

    vcBufferCopyFrom(context, buffer, values);

    for (uint32_t i = 0; i < 128; ++i)
        printf("%f ", (double)values[i]);
    printf("\n");

    vcBufferSetFree(context, set);
    vcBufferFree(context, buffer);
    vcShaderFree(context, shader);
    vcContextFree(context);
    return 0;
}