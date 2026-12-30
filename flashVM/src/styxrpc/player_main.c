/* Copyright (c) 2026 bhgv
 * EN: Run the paired headless playback owner on a delegated bidirectional Styx connection.
 * RU: Запуск парного плеера без окна на выданном двустороннем соединении Styx.
 */
#define _POSIX_C_SOURCE 200809L /* POSIX signal, socket and file status operations. */
#include "player_loop.h"
#include "player_backtrace.h"
#include "player_crash_reports.h"
#define IDE_REPORT_NAMES_ONLY /* State slot constants; this CLI does not write reports directly. */
#include "../../../common/debug/ide_report.h"
#include "../../../common/debug/ide_native_report.h"
#include "player_view.h"
#include "player_terminal.h"
#include "session_methods.h"
#include "player_peer.h"
#include "msize_config.h"
#include "flashvm/crash.h"
#include "flashvm/swf.h"
#include "styxrpc/diagnostics.h"
#include "../core/instruction_profile.h"
#include "../core/source_debug_constants.h"
#include "../standard/async_worker.h"
#include "client.h"
#include "drivers/posix/fd.h"
#include "drivers/posix/tcp.h"
#include "mux/bidir.h"
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <pthread.h>
#include <signal.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>

#define PLAYER_MIN_FD 3         /* Standard streams remain available for diagnostics. */
#define PLAYER_MUX_LIMIT 65536U /* Maximum frame on the bidirectional carrier. */
#define PLAYER_TCP_DIAL_MS 5000 /* TCP connect budget after name resolution. */

#include "player_symbols.inc"

/* EN: Emit the selected native peer profile after the last dispatch turn.
 * RU: Выдать профиль парного сервера после его последнего такта. */
static void report_diagnostics(StyxRpcServer *server)
{
    StyxRpcServerDiagnostics stats;
    if (styxrpc_server_diagnostics_read(server, &stats))
    {
        fprintf(stderr, "NATIVESTYXRPC_SERVER engine=flashvm turns=%" PRIu64
            " wait_samples=%" PRIu64 " wait_ns=%" PRIu64 " wait_max_ns=%" PRIu64
            " dispatch_samples=%" PRIu64 " dispatch_ns=%" PRIu64 " dispatch_max_ns=%" PRIu64
            " owner_io_samples=%" PRIu64 " owner_io_ns=%" PRIu64 " owner_io_max_ns=%" PRIu64 "\n",
            stats.turns, stats.waiting.samples, stats.waiting.total_ns, stats.waiting.max_ns,
            stats.dispatch.samples, stats.dispatch.total_ns, stats.dispatch.max_ns,
            stats.owner_io.samples, stats.owner_io.total_ns, stats.owner_io.max_ns);
    }
}


/* EN: Borrow the reverse namespace and own the live terminal during one playback session.
 * RU: Заимствовать встречное пространство имён и владеть терминалом в одной сессии. */
typedef struct PlayerHost
{
    StyxRpcExchange *exchange;   /* Owned application mailbox for the session. */
    StyxRpcTerminal terminal;   /* Live reserved UniBus channel for this playback. */
    struct StyxClient *session; /* Borrowed reverse filesystem mount. */
    FVM_PairedView *view;        /* Borrowed player presentation for all movie generations. */
    const PlayerSymbolFiles *symbols; /* Borrowed symbol options for every movie generation. */
    FVM_PairedMicrophone microphone; /* Explicit remote capture; owned per session. */
    FVM_PairedAudio audio; /* Explicit remote playback; owned per session. */
} PlayerHost;


/* EN: Consume one traced ActionScript string and publish it on the owner's stdout.
 * RU: Выдать одну строку ActionScript Trace в stdout владельца. */
static FVM_Result trace(FVM_Context *context, FVM_Object *receiver, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    (void)context;
    (void)receiver;
    (void)out;
    (void)state;
    if (argc == 1 && args->type == FVM_VALUE_STRING)
    {
        fwrite(args->string, 1, fvm_value_string_size(args), stdout);
        fputc('\n', stdout);
        fflush(stdout);
    }
    return FVM_OK;
}


/* EN: Bind the session's terminal, input and diagnostics to the new context.
 * RU: Подключить к новому контексту терминал, ввод и диагностику сеанса. */
static FVM_Result setup(void *state, FVM_Context *context)
{
    PlayerHost *host = state;
    FVM_Result result = attach_symbol_files(context, host->symbols);
    if (result == FVM_OK)
    {
        result = fvm_crash_configure(context, FVM_CRASH_BACKTRACE, NULL, NULL, NULL);
    }
    if (result == FVM_OK)
    {
        fvm_async_worker_fault_reporter(context, fvm_styxrpc_player_backtrace);
        result = fvm_styxrpc_player_terminal(context, &host->terminal);
    }
    if (result == FVM_OK)
    {
        result = fvm_styxrpc_host_exchange(context, host->exchange);
    }
    if (result == FVM_OK)
    {
        result = fvm_paired_view_install_input(host->view, context, host->session);
    }
    if (result == FVM_OK)
    {
        result = fvm_paired_microphone_setup(&host->microphone, context);
    }
    return result == FVM_OK ? fvm_avm1_set_trace_rooted(context, trace, NULL, NULL) : result;
}


#include "player_connection.inc"


/* EN: Send sticky local readiness to the delegated lane from a render worker.
 * RU: Передать локальную готовность выданному потоку из рабочего потока растера. */
static void wake_raster_owner(void *lane)
{
    phywake(lane);
}


/* EN: Adopt fd, attach the complementary client lane and serve playback on
 * serve_lane. Stage the optional local startup image on the same owner.
 * RU: Принять fd, подключить встречный клиентский канал и обслуживать плеер
 * на serve_lane. Подготовить необязательный стартовый SWF у того же владельца. */
static int run(int fd, FVM_ExecutionMode mode, FVM_PairedView *view, unsigned serve_lane,
    int flash_peer, const char *movie, const PlayerSymbolFiles *symbols,
    const FVM_PairedMicSource *microphone, const FVM_PairedAudioSource *audio, const volatile sig_atomic_t *stopping)
{
    FVM_Config config;
    StyxRpcMessageType exchange_type;
    StyxRpcMessageSpec exchange_spec;
    PlayerHost host = {0};
    FVM_Runtime *runtime = NULL;
    FVM_StyxRpcPlayback *playback = NULL;
    StyxRpcServer *server = NULL;
    PlayerPeerChannels channels = {0};
    PlayerPrograms programs = {0};
    int status = 1;
    int named = 0;
    PhyBidir *mux;
    unsigned client_lane = serve_lane == PLAYER_SERVE_FORWARD ? PLAYER_SERVE_REVERSE : PLAYER_SERVE_FORWARD;
    StyxClient *root = NULL;
    size_t symbol_size = 0;
    const char *primary = symbols->primary;
    unsigned char *map = primary ? fvm_styxrpc_player_local_bytes(primary, FVM_SWD_MAX_BYTES, &symbol_size) : NULL;
    if (primary && !map)
    {
        fprintf(stderr, "flashvm_styx_player: cannot read SWD %s\n", primary);
        close(fd);
        return 2;
    }
    mux = phybidircreate_lanes(phyposixfd(fd, PHY_STREAM | PHY_ORDERED | PHY_RELIABLE),
        PLAYER_MUX_LIMIT, flash_peer ? PHY_BIDIR_MAX_LANES : PHY_BIDIR_LANES);
    if (mux && !flash_peer)
    {
        root = styxclientmountphy(phybidirchannel(mux, client_lane), styxconfiguredmsize(PLAYER_MSIZE), "flash", "", PLAYER_WAIT_MS,
            PLAYER_TAGS);
    }
    host.view = view;
    host.symbols = symbols;
    host.microphone.source = *microphone;
    host.audio.source = *audio;
    if (mux && (root || flash_peer) && fvm_config_init(&config) == FVM_OK &&
        fvm_runtime_create(&config, &runtime) == FVM_OK)
    {
        FVM_StyxRpcPlaybackSpec spec = {0};
        spec.runtime = runtime;
        spec.session = root;
        spec.upload_limit = FVM_SWF_DEFAULT_LIMIT;
        spec.mode = mode;
        spec.setup = setup;
        spec.host = &host;
        if (fvm_styxrpc_playback_create(&spec, &playback) == FVM_OK &&
            fvm_styxrpc_player_programs(playback, &programs, !flash_peer))
        {
            const char *profile = getenv(STYXRPC_DIAGNOSTICS_ENV);
            RemotePhy *lane = phybidirchannel(mux, serve_lane);
            playback->symbols = map;
            playback->symbol_size = symbol_size;
            playback->awaiting_session = flash_peer;
            playback->defer_command_tick = 1;
            playback->retain_root_pcm = !flash_peer && host.audio.source.path != NULL;
            server = styxrpc_server_create(lane, &styxrpc_module_slot_tree,
                fvm_styxrpc_playback_slot(playback));
            playback->message_server = server;
            playback->wake_lane = server ? lane : NULL;
            if (server)
            {
                fvm_paired_view_notify(view, wake_raster_owner, lane);
                fvm_paired_view_watch(view, mux, serve_lane, lane);
            }
            if (profile && !strcmp(profile, "1"))
            {
                styxrpc_server_diagnostics_enable(server);
            }
            fvm_styxrpc_debug_init(playback, server);
        }
    }
    host.exchange = styxrpc_exchange_create();
    if (host.exchange)
    {
        styxrpc_exchange_spec(host.exchange, 1, &exchange_type, &exchange_spec);
    }
    if (server && host.exchange && fvm_styxrpc_player_publish_terminal(server, &host.terminal) &&
        styxrpc_messages_publish(server, STYXRPC_EXCHANGE_DEFAULT, &exchange_spec) == STYXRPC_OK)
    {
        if (flash_peer)
        {
            root = fvm_styxrpc_player_peer_mount(server, phybidirchannel(mux, client_lane),
                playback->wake_lane, &named);
            playback->spec.session = root;
            playback->awaiting_session = 0;
        }
        else
        {
            fvm_styxrpc_player_dis_channels(playback, server, root, &channels);
        }
        host.session = root;
        host.microphone.session = root;
        host.audio.session = root;
        if (!root)
        {
            fputs("flashvm_styx_player: cannot mount the FlashVM peer\n", stderr);
        }
        else if (named && !fvm_styxrpc_player_peer_channels(playback, mux, serve_lane, &channels))
        {
            fputs("flashvm_styx_player: cannot attach the peer channel service\n", stderr);
        }
        else if (movie && !fvm_styxrpc_player_peer_movie(playback, movie))
        {
            fprintf(stderr, "flashvm_styx_player: cannot load startup SWF %s\n", movie);
        }
        else
        {
            status = fvm_styxrpc_player_loop(server, playback, host.view, &host.terminal, &host.microphone, &host.audio, stopping);
            fvm_paired_audio_cancel(&host.audio);
            fvm_paired_mic_stop(host.microphone.worker);
            if (!status && (!stopping || !__atomic_load_n(stopping, __ATOMIC_ACQUIRE)) &&
                !fvm_paired_view_capture(view, playback))
            {
                fputs("flashvm_styx_player: could not capture the final movie frame\n", stderr);
                status = 1;
            }
        }
    }
    else
    {
        fputs("flashvm_styx_player: cannot attach the paired session\n", stderr);
    }
    fvm_paired_view_watch(view, NULL, 0, NULL);
    fvm_paired_view_notify(view, NULL, NULL);
    fvm_styxrpc_playback_retire_movie(playback);
    report_diagnostics(server);
    styxrpc_server_destroy(server);
    fvm_styxrpc_player_peer_close(&channels);
    fvm_styxrpc_playback_destroy(playback);
    fvm_styxrpc_player_programs_close(&programs);
    styxrpc_exchange_destroy(host.exchange);
    fvm_runtime_destroy(runtime);
    styxclientshutdown(root);
    fvm_paired_mic_destroy(host.microphone.worker);
    fvm_paired_audio_destroy(&host.audio);
    styxclientfree(root);
    phybidirfree(mux);
    free(map);
    return status;
}


/* EN: Start opt-in process diagnostics before the first guest session.
 * RU: Включить запрошенную диагностику процесса до первой гостевой сессии. */
static int start_profiles(void)
{
    const char *rpc = getenv(STYXRPC_DIAGNOSTICS_ENV);
    const char *instructions = getenv(FVM_INSTRUCTION_PROFILE_ENV);
    const char *functions = getenv(FVM_FUNCTION_PROFILE_ENV);
    if (rpc && !strcmp(rpc, "1"))
    {
        styxrpc_call_diagnostics_enable("flashvm");
    }
    if ((instructions && !strcmp(instructions, "1") && !fvm_instruction_profile_start()) ||
        (functions && !strcmp(functions, "1") && !fvm_function_profile_start()))
    {
        fputs("flashvm_styx_player: cannot initialize profiling\n", stderr);
        return 0;
    }
    return 1;
}


#include "player_daemon.inc"


/* EN: Validate launch options, then serve a delegated stream or a local listener.
 * RU: Проверить параметры и обслужить переданный поток или локальный сокет. */
int main(int argc, char **argv)
{
    FVM_ExecutionMode mode = fvm_jit_available() ? FVM_EXECUTION_JIT : FVM_EXECUTION_INTERPRETER;
    FVM_PairedView *view = NULL;
    const char *capture = NULL;
    const char *movie = NULL;
    PlayerSymbolFiles symbols = {0};
    FVM_PairedMicSource microphone = {0};
    FVM_PairedAudioSource audio = {0};
    unsigned serve_lane = PLAYER_SERVE_FORWARD;
    int flash_peer = 0;
    int windowed = 0, mode_seen = 0;
    int fd, i, result, dial, listen_once, daemon_mode;
    if (argc == 5 && !strcmp(argv[1], "--symbolize-ide-crash"))
    {
        return fvm_player_symbolize_crash(argv[2], argv[3], argv[4]);
    }
    if (argc == 2 && !strcmp(argv[1], "--help"))
    {
        puts("usage: flashvm_styx_player (--fd FD | --listen HOST PORT | --connect HOST PORT | --daemon SOCKET)\n"
             "       [--peer forward|reverse [--movie FILE]] [--symbols FILE.swd|FILE.sources]\n"
             "       [--symbols-for MOVIE.swf MOVIE.swd]...\n"
             "       [--microphone DATA CTL RATE CHANNELS] [--audioqueue PATH RATE CHANNELS] (DisVM only)\n"
             "       [--jit | --legacy-jit | --no-jit] [--window] [--capture PATH]");
        return 0;
    }
    ide_native_report_start("FlashVM", IDE_REPORT_NATIVE_FLASH, IDE_REPORT_THREADS_FLASH);
    dial = argc >= 4 && !strcmp(argv[1], "--connect");
    listen_once = argc >= 4 && !strcmp(argv[1], "--listen");
    daemon_mode = argc >= 3 && !strcmp(argv[1], "--daemon");
    if (!dial && !listen_once && !daemon_mode && (argc < 3 || strcmp(argv[1], "--fd")))
    {
        fputs("flashvm_styx_player: expected --fd FD, --listen HOST PORT, --connect HOST PORT or --daemon SOCKET\n", stderr);
        return 2;
    }
    for (i = dial || listen_once ? 4 : 3; i < argc; ++i)
    {
        if (!mode_seen && (!strcmp(argv[i], "--jit") || !strcmp(argv[i], "--legacy-jit") ||
            !strcmp(argv[i], "--no-jit")))
        {
            mode_seen = 1;
            if (!strcmp(argv[i], "--no-jit"))
            {
                mode = FVM_EXECUTION_INTERPRETER;
            }
            else
            {
                if (!fvm_jit_available())
                {
                    fputs("flashvm_styx_player: JIT unavailable\n", stderr);
                    return 2;
                }
                mode = !strcmp(argv[i], "--legacy-jit") ? FVM_EXECUTION_LEGACY_JIT : FVM_EXECUTION_JIT;
            }
        }
        else if (!windowed && !strcmp(argv[i], "--window"))
        {
            windowed = 1;
        }
        else if (!capture && !strcmp(argv[i], "--capture") && i + 1 < argc && argv[i + 1][0])
        {
            capture = argv[++i];
        }
        else if (!flash_peer && !strcmp(argv[i], "--peer") && i + 1 < argc &&
            (!strcmp(argv[i + 1], "forward") || !strcmp(argv[i + 1], "reverse")))
        {
            flash_peer = 1;
            serve_lane = !strcmp(argv[++i], "reverse") ? PLAYER_SERVE_REVERSE : PLAYER_SERVE_FORWARD;
        }
        else if (!microphone.data && !strcmp(argv[i], "--microphone") && i + 4 < argc)
        {
            if (!fvm_paired_microphone_parse(&microphone, argv + i + 1))
            {
                fputs("flashvm_styx_player: invalid DisVM microphone grant\n", stderr);
                return 2;
            }
            i += 4;
        }
        else if (!audio.path && !strcmp(argv[i], "--audioqueue") && i + 3 < argc)
        {
            if (!fvm_paired_audio_parse(&audio, argv + i + 1))
            {
                fputs("flashvm_styx_player: invalid DisVM audio queue grant\n", stderr);
                return 2;
            }
            i += 3;
        }
        else if (!movie && !strcmp(argv[i], "--movie") && i + 1 < argc && argv[i + 1][0])
        {
            movie = argv[++i];
        }
        else if (!symbols.primary && !strcmp(argv[i], "--symbols") && i + 1 < argc && argv[i + 1][0])
        {
            symbols.primary = argv[++i];
        }
        else if (!strcmp(argv[i], "--symbols-for") && i + 2 < argc && argv[i + 1][0] && argv[i + 2][0] &&
                 symbols.count < FVM_SWD_MAX_IMAGES)
        {
            PlayerSymbolPair *pair = &symbols.pairs[symbols.count++];
            pair->swf = argv[++i];
            pair->swd = argv[++i];
        }
        else
        {
            fputs("flashvm_styx_player: invalid option or missing option argument\n", stderr);
            return 2;
        }
    }
    if (symbols.primary && symbols.count == FVM_SWD_MAX_IMAGES)
    {
        fputs("flashvm_styx_player: too many SWD bundles\n", stderr);
        return 2;
    }
    if ((microphone.data || audio.path) && flash_peer)
    {
        fputs("flashvm_styx_player: --microphone and --audioqueue require a DisVM peer\n", stderr);
        return 2;
    }
    if (movie && !flash_peer)
    {
        fputs("flashvm_styx_player: --movie requires --peer\n", stderr);
        return 2;
    }
    if (daemon_mode)
    {
        if (flash_peer)
        {
            fputs("flashvm_styx_player: --daemon serves DisVM clients\n", stderr);
            return 2;
        }
        if (!start_profiles())
        {
            return 1;
        }
        result = run_daemon(argv[2], mode, windowed, capture, &symbols, &microphone, &audio);
        fvm_instruction_profile_report();
        fvm_function_profile_report();
        return result;
    }
    fd = -1;
    if (!dial && !listen_once)
    {
        fd = connected(argv[2]);
        if (fd < 0)
        {
            fputs("flashvm_styx_player: expected --fd FD for a connected stream\n", stderr);
            return 2;
        }
    }
    if (windowed || capture)
    {
        view = fvm_paired_view_create(windowed, capture);
        if (!view)
        {
            return 2;
        }
    }
    if (dial || listen_once)
    {
        fd = open_tcp(argv[2], argv[3], listen_once);
    }
    if (fd < 0)
    {
        fputs("flashvm_styx_player: cannot open TCP Styx endpoint\n", stderr);
        result = 2;
    }
    else if (!start_profiles())
    {
        close(fd);
        result = 1;
    }
    else
    {
        result = run(fd, mode, view, serve_lane, flash_peer, movie, &symbols, &microphone, &audio, NULL);
        fvm_instruction_profile_report();
        fvm_function_profile_report();
    }
    fvm_paired_view_destroy(view);
    return result;
}
