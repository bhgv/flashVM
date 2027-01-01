/* Copyright (c) 2027 bhgv
 * EN: Probe the renderer separately from measuring actual mesh passes.
 * RU: Проверять драйвер отдельно от учёта реальных проходов модели.
 */


/* EN: Report the driver's classification without requiring a movie, SDL
 * window or peer. Diagnostic mode accepts software to show its actual name.
 * RU: Показать тип драйвера без фильма, окна SDL или второй VM.
 * Допустить программный драйвер для вывода его настоящего имени. */
static int renderer_info(void)
{
    FVM_Stage3DRendererInfo info;
    info.struct_size = sizeof(info);
    if (fvm_stage3d_probe_renderer(FVM_STAGE3D_ALLOW_SOFTWARE_GL, &info) != FVM_OK)
    {
        return 1;
    }
    printf("auto=%s gles3=%s driver=%s status=%s\n", info.hardware ? "gles3" : "cpu",
        info.hardware ? "hardware" : info.gles ? "software" : "unavailable",
        info.renderer[0] ? info.renderer : "-", info.status);
    return 0;
}


/* EN: Check a hardware-only request before opening a listener or adopting
 * a stream. The movie's own device is created on demand by the VM owner.
 * RU: До запуска сервера или приёма потока проверить требование аппаратного
 * GLES. Собственное устройство фильма создаётся по запросу в потоке VM. */
static int hardware_available(void)
{
    FVM_Stage3DRendererInfo info;
    info.struct_size = sizeof(info);
    if (fvm_stage3d_probe_renderer(FVM_STAGE3D_GLES3, &info) == FVM_OK && info.hardware)
    {
        return 1;
    }
    fputs("flashvm_styx_player: GLES3 hardware unavailable. Run --list-renderers or use --renderer auto.\n", stderr);
    return 0;
}


/* EN: Sample the last live generation on the idle owner before retirement.
 * The counters include icon previews. No probing when no mesh was drawn.
 * RU: Перед удалением последнего фильма прочитать счётчики у свободного
 * владельца. Они включают миниатюры. Без сетки запуск драйвера не нужен. */
static void report_mesh(FVM_Context *context)
{
    FVM_Stage3DRendererInfo info;
    info.struct_size = sizeof(info);
    if (context && fvm_stage3d_mesh_renderer_info(context, &info) == FVM_OK)
    {
        fprintf(stderr, "FlashVM mesh hardware=%d gles_draws=%lu cpu_draws=%lu driver=%s status=%s\n",
            info.hardware, info.gles_draws, info.cpu_draws,
            info.renderer[0] ? info.renderer : "-", info.status);
    }
}
