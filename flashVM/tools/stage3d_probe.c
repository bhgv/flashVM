/* Copyright (c) 2026 bhgv
 * EN: Run the same verified Stage3D driver probe as Context3D without an SWF.
 * RU: Выполнить ту же проверку драйвера, что и Context3D, без загрузки SWF.
 */
#include "../src/capi/graphics_acceleration.h"
#include <stdio.h>
#include <string.h>


/* EN: With no arguments test automatic selection. --require-gpu fails on CPU.
 * --allow-software-gl includes Mesa software drivers for diagnostic runs.
 * Exit 2 on invalid usage, 1 on initialization or required device failure.
 * RU: Без аргументов проверить автовыбор. --require-gpu требует GPU.
 * --allow-software-gl разрешает программный GL для диагностики.
 * Код 2 при ошибке параметров, 1 при ошибке устройства или отсутствии GPU. */
int main(int argc, char **argv)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    const FVM_Stage3DRendererInfo *info;
    int require = argc == 2 && !strcmp(argv[1], "--require-gpu");
    int software = argc == 2 && !strcmp(argv[1], "--allow-software-gl");
    int failed;
    if (argc != 1 && !require && !software)
    {
        fprintf(stderr, "Usage: flashvm_stage3d_probe [--require-gpu | --allow-software-gl]\n");
        return 2;
    }
    if (fvm_graphics_device_config_init(&config) != FVM_OK ||
        fvm_graphics_device_create_cpu(&config, &device) != FVM_OK)
    {
        fprintf(stderr, "Stage3D device initialization failed\n");
        return 1;
    }
    fvm_graphics_accelerate(device, software ? FVM_STAGE3D_ALLOW_SOFTWARE_GL : FVM_STAGE3D_AUTO);
    info = &device->renderer;
    printf("backend=%s\nhardware=%d\nrenderer=%s\nstatus=%s\n",
        info->gles ? "gles3" : "cpu", info->hardware,
        info->renderer[0] ? info->renderer : "none", info->status);
    failed = (require && !info->hardware) || (software && !info->gles);
    fvm_graphics_device_destroy(device);
    return failed;
}
