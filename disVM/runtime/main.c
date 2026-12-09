/* Copyright (c) 2026 bhgv
 * EN: Compose private runtime source modules in their dependency order. They
 * retain one translation unit: no public ABI or global execution lock is added.
 * RU: Подключить закрытые модули runtime в порядке зависимостей. Они сохраняют
 * единый translation unit без нового публичного ABI или общего замка исполнения.
 */
#include "host_runtime/host_state.inc"
#include "child_wait.h"
#include "pipe_sys.h"
#include "migration/activation.h"
#include "migration/ids.h"
#include "diagnostics/instruction_profile.h"
#include "diagnostics/function_profile.h"
#ifdef DVM_TERMINAL_LAUNCH
#include "styxrpc/diagnostics.h"
#include "migration/mounted.h"
#endif
#include "vfs/result_channels.h"
#include "vfs/volume/options.h"
#include "host_runtime/diagnostics_and_files.inc"
#include "host_runtime/cancellations_and_stdio.inc"
#include "host_runtime/provider_waits.inc"
#include "host_runtime/socket_stdio.inc"
#include "host_runtime/input_and_arena.inc"
#include "host_runtime/errors_and_spawn.inc"
#include "host_runtime/channel_claims.inc"
#include "host_runtime/mixed_alt.inc"
#include "host_runtime/process_control.inc"
#include "host_runtime/channel_retirement.inc"
#include "host_runtime/modules_and_boot.inc"
#include "host_runtime/owner_requests.inc"
#include "host_runtime/debug_location.inc"
#include "host_runtime/migration_wait.inc"
#include "host_runtime/debug_execution.inc"
#include "host_runtime/dispatch.inc"
#include "host_runtime/execution.inc"
#include "host_runtime/gdb_launch.inc"

static int runtime_main(int argc, char **argv, DVM_LaunchHandoff *handoff, int launch_listener);

#include "host_runtime/options.inc"


/* EN: Keep host mount options alive through all startup paths and release them at return.
 * RU: Удержать параметры томов до возврата из запуска и освободить их. */
static int runtime_main(int argc, char **argv, DVM_LaunchHandoff *handoff, int launch_listener)
{
    DVM_VolumeOptions volumes = {0};
    int status = runtime_main_configured(argc, argv, handoff, launch_listener, &volumes);
    dvm_volume_options_free(&volumes);
    return status;
}

#define IDE_REPORT_NAMES_ONLY /* CLI configuration needs the shared slot names. */
#include "../../common/debug/ide_report.h"
#include "../../common/debug/ide_native_report.h"
#include "host_runtime/launch_cli.inc"
#include "host_runtime/system_entries.inc"
