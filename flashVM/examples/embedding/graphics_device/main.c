/* Copyright (c) 2026 bhgv
 * EN: Clear, present and copy a tiny host-owned image, then demonstrate loss.
 * RU: Очистить, показать и скопировать маленькое изображение, затем показать потерю.
 */
#include "flashvm/graphics_device.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* EN: Run a native-only tutorial with cleanup on every path.
 * RU: Исполнить нативный пример с освобождением на всех путях. */
int main(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsDeviceInfo info;
    FVM_GraphicsMemory memory; /* Logical device payload / Логический объём устройства. */
    FVM_GraphicsPipelineState pipeline;
    FVM_GraphicsPipelineState accepted;
    FVM_RasterColor color = {18, 52, 86, 255};
    FVM_GraphicsCommand commands[3];
    size_t i;
    size_t completed = 0;
    unsigned char pixels[4 * 3 * 4];
    int ok;
    info.struct_size = sizeof(info);
    memory.struct_size = sizeof(memory);
    accepted.struct_size = sizeof(accepted);
    memset(commands, 0, sizeof(commands));
    for (i = 0; i < 3; ++i)
    {
        commands[i].struct_size = sizeof(commands[i]);
    }
    commands[0].kind = FVM_GRAPHICS_COMMAND_CLEAR;
    commands[0].args.color = color;
    commands[1].kind = FVM_GRAPHICS_COMMAND_PRESENT;
    commands[2].kind = FVM_GRAPHICS_COMMAND_FINISH;
    ok = fvm_graphics_device_config_init(&config) == FVM_OK &&
        fvm_graphics_device_create_cpu(&config, &device) == FVM_OK &&
        fvm_graphics_device_configure(device, 4, 3) == FVM_OK &&
        fvm_graphics_device_memory(device, &memory) == FVM_OK &&
        memory.used == 96 && memory.surfaces == memory.used &&
        fvm_graphics_pipeline_init(&pipeline, 4, 3) == FVM_OK &&
        fvm_graphics_device_set_pipeline(device, &pipeline) == FVM_OK &&
        fvm_graphics_device_get_pipeline(device, &accepted) == FVM_OK &&
        accepted.viewport.width == 4 && accepted.viewport.height == 3 &&
        fvm_graphics_device_submit(device, commands, 3, &completed) == FVM_OK && completed == 3 &&
        fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK;
    if (ok)
    {
        printf("pipeline viewport %u x %u\n", accepted.viewport.width, accepted.viewport.height);
        printf("RGBA %u %u %u %u\n", (unsigned int)pixels[0], (unsigned int)pixels[1],
            (unsigned int)pixels[2], (unsigned int)pixels[3]);
        ok = fvm_graphics_device_lose(device) == FVM_OK &&
            fvm_graphics_device_info(device, &info) == FVM_OK &&
            info.lost && !info.used_bytes &&
            fvm_graphics_device_memory(device, &memory) == FVM_OK && !memory.used;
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
