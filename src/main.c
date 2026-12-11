#include <stdio.h>
#include "vc.h"
#include "main.shader"

int main(void) {
    VcContext context = vcContextCreate();
    printf("Choesen device: %s\n", vcContextGetPhysicalDeviceProperties(context)->deviceName);

    VcShader shader = vcShaderCreate(context, shader_main, shader_main_len);

    float values[1024] = {0};
    VcBuffer buffer = vcBufferCreate(context, 1024 * sizeof(float));
    vcBufferCopyInto(context, buffer, values);

    VcBufferSet set = vcBufferSetCreate(context, &buffer, 1);

    // vcShaderBindSets(context, shader, &set, 1);
    // vcShaderDispatch(context, shader);

    vcBufferCopyFrom(context, buffer, values);

    for (uint32_t i = 0; i < 10; ++i)
        printf("%f ", (double)values[i]);
    printf("\n");

    vcBufferSetFree(context, set);
    vcBufferFree(context, buffer);
    vcShaderFree(context, shader);
    vcContextFree(context);
    return 0;
}