/* Copyright (c) 2026 bhgv
 * EN: Command-line admission and transport selection for the paired player.
 * RU: Допуск аргументов и выбор транспорта парного плеера.
 */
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
    FVM_PairedCameraSource camera = {0};
    FVM_PairedInputSource input = {0};
    unsigned input_kinds = 0;
    FVM_PairedInputRoute input_route = FVM_PAIRED_ROUTE_DEFAULT;
    FVM_PairedTerminalInput *terminal_input = NULL;
    int terminal_fd = -1;
    int renderer = -1; /* EN/RU: Implicit auto is quiet / по умолчанию без отчёта. */
    unsigned serve_lane = PLAYER_SERVE_FORWARD;
    int flash_peer = 0;
    int windowed = 0, mode_seen = 0;
    int fd, i, result, dial, listen_once, daemon_mode;
    if (argc == 5 && !strcmp(argv[1], "--symbolize-ide-crash"))
    {
        return fvm_player_symbolize_crash(argv[2], argv[3], argv[4]);
    }
    if (argc == 2 && !strcmp(argv[1], "--list-renderers"))
    {
        return renderer_info();
    }
    if (argc == 2 && !strcmp(argv[1], "--help"))
    {
        puts("usage: flashvm_styx_player (--fd FD | --listen HOST PORT | --connect HOST PORT | --daemon SOCKET)\n"
             "       [--peer forward|reverse [--movie FILE]] [--symbols FILE.swd|FILE.sources]\n"
             "       [--symbols-for MOVIE.swf MOVIE.swd]...\n"
             "       [--microphone DATA CTL RATE CHANNELS] [--audioqueue PATH RATE CHANNELS] (DisVM only)\n"
             "       [--camera DATA CTL WIDTH HEIGHT] [--input DATA CTL CONTACTS] (DisVM only)\n"
             "       [--jit | --legacy-jit | --no-jit] [--window] [--capture PATH]");
        puts("       [--renderer auto|cpu|gles3|gles3-software] (default auto, explicit modes report mesh draws)");
        puts("       [--input-route flashvm|disvm] (default FlashVM; bare --input selects DisVM)");
        puts("       [--disvm-input-kinds LIST] (subset of keyboard,mouse,touch, requires --input)");
        puts("       [--terminal-input-fd FD] (separate DisVM-mounted input provider; requires --window and --input)");
        puts("       flashvm_styx_player --list-renderers");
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
        else if (!strcmp(argv[i], "--renderer") && i + 1 < argc)
        {
            int value = fvm_renderer_option(argv[++i]);
            if (value < 0 || (renderer >= 0 && value != renderer))
            {
                fputs("flashvm_styx_player: invalid or conflicting --renderer\n", stderr);
                return 2;
            }
            renderer = value;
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
        else if (!camera.data && !strcmp(argv[i], "--camera") && i + 4 < argc)
        {
            if (!fvm_paired_camera_parse(&camera, argv + i + 1))
            {
                fputs("flashvm_styx_player: invalid DisVM camera grant\n", stderr);
                return 2;
            }
            i += 4;
        }
        else if (input_route == FVM_PAIRED_ROUTE_DEFAULT && !strcmp(argv[i], "--input-route") && i + 1 < argc &&
            (!strcmp(argv[i + 1], "flashvm") || !strcmp(argv[i + 1], "disvm")))
        {
            input_route = !strcmp(argv[++i], "disvm") ? FVM_PAIRED_ROUTE_DISVM : FVM_PAIRED_ROUTE_FLASHVM;
        }
        else if (!input_kinds && !strcmp(argv[i], "--disvm-input-kinds") && i + 1 < argc)
        {
            input_kinds = fvm_paired_input_kinds(argv[++i]);
            if (!input_kinds)
            {
                fputs("flashvm_styx_player: invalid DisVM input kinds\n", stderr);
                return 2;
            }
        }
        else if (!input.data && !strcmp(argv[i], "--input") && i + 3 < argc)
        {
            if (!fvm_paired_input_parse(&input, argv + i + 1))
            {
                fputs("flashvm_styx_player: invalid DisVM input grant\n", stderr);
                return 2;
            }
            i += 3;
        }
        else if (terminal_fd < 0 && !strcmp(argv[i], "--terminal-input-fd") && i + 1 < argc)
        {
            terminal_fd = connected(argv[++i]);
            if (terminal_fd < 0)
            {
                fputs("flashvm_styx_player: invalid terminal input transport\n", stderr);
                return 2;
            }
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
    input.initial_route = input_route;
    input.kinds = input_kinds;
    if (input_kinds && !input.data)
    {
        fputs("flashvm_styx_player: --disvm-input-kinds requires --input DATA CTL CONTACTS\n", stderr);
        return 2;
    }
    if (input_route == FVM_PAIRED_ROUTE_DISVM && !input.data)
    {
        fputs("flashvm_styx_player: disvm input route requires --input DATA CTL CONTACTS\n", stderr);
        return 2;
    }
    if (symbols.primary && symbols.count == FVM_SWD_MAX_IMAGES)
    {
        fputs("flashvm_styx_player: too many SWD bundles\n", stderr);
        return 2;
    }
    if ((microphone.data || audio.path || camera.data || input.data) && flash_peer)
    {
        fputs("flashvm_styx_player: --microphone, --audioqueue, --camera and --input require a DisVM peer\n", stderr);
        return 2;
    }
    if (movie && !flash_peer)
    {
        fputs("flashvm_styx_player: --movie requires --peer\n", stderr);
        return 2;
    }
    if (terminal_fd >= 0 && (!windowed || !input.data || daemon_mode || flash_peer))
    {
        fputs("flashvm_styx_player: terminal input requires a window, --input and one DisVM session\n", stderr);
        return 2;
    }
    if (renderer == FVM_STAGE3D_GLES3 && !hardware_available())
    {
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
        result = run_daemon(argv[2], mode, renderer, windowed, capture, &symbols, &microphone, &audio, &camera, &input);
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
    if (terminal_fd >= 0)
    {
        int distinct = 1;
        struct stat primary, terminal;
        if (fd >= 0)
        {
            distinct = !fstat(fd, &primary) && !fstat(terminal_fd, &terminal) &&
                (primary.st_dev != terminal.st_dev || primary.st_ino != terminal.st_ino);
        }
        if (!distinct || !(terminal_input = fvm_paired_terminal_input_start(terminal_fd, input.contacts)))
        {
            fputs("flashvm_styx_player: cannot publish distinct terminal input transport\n", stderr);
            if (fd >= 0)
            {
                close(fd);
            }
            fvm_paired_view_destroy(view);
            return 2;
        }
        fvm_paired_view_terminal_input(view, fvm_paired_terminal_input_source(terminal_input));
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
        result = run(fd, mode, renderer, view, serve_lane, flash_peer, movie, &symbols, &microphone, &audio, &camera, &input, NULL);
        fvm_instruction_profile_report();
        fvm_function_profile_report();
    }
    fvm_paired_view_destroy(view);
    fvm_paired_terminal_input_destroy(terminal_input);
    return result;
}
