#include <stdio.h>
#include <string.h>
#include "vc.h"

int main(void) {
    VcContext context = vcContextCreate();
    printf("Chose device: %s\n", vcContextDeviceName(context));

    VcBuffer buffer = vcBufferCreate(context, sizeof(int), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

    void* map = vcBufferMap(context, buffer);

    if (map)
        memcpy(map, (int[]){10}, 1 * sizeof(int));
    else
        printf("Could not map memory!");
    
    vcBufferUnmap(context, buffer, &map);
    
    vcContextFree(&context);
    return 0;
}