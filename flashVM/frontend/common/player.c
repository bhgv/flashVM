/* Copyright (c) 2026 bhgv
 * EN: Shared player composition implementation; included in owner-thread dependency order.
 * RU: Shared player composition; подключается в порядке owner-thread зависимостей.
 */

#include "../../src/gc/background/background.h"
#include "../../src/swf/script_sound.h"
#ifdef FVM_DESKTOP_STYX_CHANNELS
#include "flashvm/async.h"
#include "flashvm/styxrpc_channel.h"
#endif
#include "flashvm/movie_preview.h"
#include "player_impl/platform_io.inc"
#include "player_impl/presentation.inc"
#include "player_impl/background.inc"
#include "player_impl/navigation_queue.inc"
#include "player_impl/data_navigation.inc"
#include "player_impl/navigation_requests.inc"
#include "player_impl/navigation_levels.inc"
#include "player_impl/navigation_bindings.inc"
#include "player_impl/playback.inc"
#include "player_impl/source_buffers.inc"
#include "player_impl/library_source.inc"
#include "player_impl/resource_service.inc"
#include "player_impl/source_run.inc"
#include "player_impl/managed_run.inc"
#include "player_impl/run_modes.inc"
#include "player_impl/network_cli.inc"
