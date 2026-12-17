/* Copyright (c) 2026 bhgv
 * EN: Observe a video policy SWF using the supported desktop HTTP owner and trace hook.
 * RU: Сверять SWF с политикой видео через штатный HTTP-плеер и обработчик трассы.
 */
#include "../common/player.h"
#include "../common/http_policy.h"
#if defined(FVM_DESKTOP_SOCKET_HTTP)
#include "../common/socket_http.h"
#else
#include "../common/http.h"
#endif
#include "flashvm/avm1.h"
#include "flashvm/jit.h"
#include <stdio.h>
#include <string.h>


/* EN: Publish each counted trace line without retaining VM values.
 * RU: Вывести строку трассы известной длины без удержания значений ВМ. */
static FVM_Result trace(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv,
                        FVM_Value *out, void *userdata)
{
    (void)context;
    (void)self;
    (void)userdata;
    fvm_value_undefined(out);
    if (argc && argv[0].type == FVM_VALUE_STRING)
    {
        fwrite(argv[0].string, 1, fvm_value_string_size(argv), stdout);
        fputc('\n', stdout);
    }
    return FVM_OK;
}


/* EN: Install the trace sink before the document starts on the normal window owner.
 * RU: Установить приёмник трассы у владельца окна до запуска документа. */
static FVM_DesktopPlaybackCommand ready(const FVM_DesktopPlaybackState *state, void *userdata)
{
    FVM_Result *status = (FVM_Result *)userdata;
    if (state->phase == FVM_DESKTOP_PLAYBACK_READY)
    {
        *status = fvm_avm1_set_trace_rooted(state->context, trace, NULL, NULL);
        if (*status != FVM_OK)
        {
            return FVM_DESKTOP_PLAYBACK_STOP;
        }
    }
    return FVM_DESKTOP_PLAYBACK_KEEP;
}


/* EN: Run the supplied loopback SWF URL with bounded asynchronous native loading.
 * RU: Воспроизвести SWF с заданного адреса loopback с ограниченной фоновой загрузкой. */
int main(int argc, char **argv)
{
    FVM_DesktopOptions options;
    FVM_DesktopBackgroundLoader loader;
    FVM_DesktopLoadMonitor monitor;
    FVM_DesktopPlaybackControl control;
    FVM_DesktopHTTPPolicy policy;
    FVM_DesktopSource source;
    FVM_Result trace_status = FVM_OK;
    const char *error = NULL;
    int status;
    if (argc != 3 || !fvm_desktop_http_policy_init(&policy))
    {
        return 2;
    }
    fvm_desktop_options_init(&options);
    options.mode = strcmp(argv[1], "--jit") ? FVM_EXECUTION_INTERPRETER : FVM_EXECUTION_JIT;
    if (options.mode == FVM_EXECUTION_JIT && !fvm_jit_available())
    {
        return 77;
    }
    options.fps = 120;
    options.frames = 180;
    options.mute = 1;
    fvm_desktop_background_loader_init(&loader);
    loader.max_loads = 8;
    policy.max_redirects = 2;
    loader.transfer.userdata = &policy;
#if defined(FVM_DESKTOP_SOCKET_HTTP)
    loader.transfer.fetch = fvm_desktop_socket_transfer_policy;
#else
    if (!fvm_desktop_http_background_supported())
    {
        return 77;
    }
    loader.transfer.fetch = fvm_desktop_http_transfer_policy;
#endif
    fvm_desktop_load_monitor_init(&monitor);
    monitor.asynchronous = 1;
    fvm_desktop_playback_control_init(&control);
    control.notify = ready;
    control.userdata = &trace_status;
    memset(&source, 0, sizeof(source));
    source.kind = FVM_DESKTOP_SOURCE_URL;
    source.location = argv[2];
    status = fvm_desktop_run_source_background_controlled(&options, &source, &loader, &monitor, &control, &error);
    if (error)
    {
        fprintf(stderr, "%s\n", error);
    }
    return trace_status == FVM_OK ? status : 1;
}
