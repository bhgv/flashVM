/* Copyright (c) 2026 bhgv
 * EN: Clear, present and copy a tiny host-owned image, then demonstrate loss.
 * RU: Очистить, показать и скопировать маленькое изображение, затем показать потерю.
 */
#include "flashvm/graphics_device.h"
#include <stdio.h>
#include <stdlib.h>


/* EN: Run a native-only tutorial with cleanup on every path.
 * RU: Исполнить нативный пример с освобождением на всех путях. */
int main(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsDeviceInfo info;
    FVM_RasterColor color = {18, 52, 86, 255};
    unsigned char pixels[4 * 3 * 4];
    int ok;
    info.struct_size = sizeof(info);
    ok = fvm_graphics_device_config_init(&config) == FVM_OK &&
        fvm_graphics_device_create_cpu(&config, &device) == FVM_OK &&
        fvm_graphics_device_configure(device, 4, 3) == FVM_OK &&
        fvm_graphics_device_clear(device, color) == FVM_OK &&
        fvm_graphics_device_present(device) == FVM_OK &&
        fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK;
    if (ok)
    {
        printf("RGBA %u %u %u %u\n", (unsigned int)pixels[0], (unsigned int)pixels[1],
            (unsigned int)pixels[2], (unsigned int)pixels[3]);
        ok = fvm_graphics_device_lose(device) == FVM_OK &&
            fvm_graphics_device_info(device, &info) == FVM_OK &&
            info.lost && !info.used_bytes;
    }
    if (ok)
    {
        puts("lost: all payload released");
        ok = fvm_graphics_device_restore(device) == FVM_OK;
    }
    fvm_graphics_device_destroy(device);
    if (!ok)
    {
        fputs("graphics device example failed\n", stderr);
    }
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
