/* Copyright (c) 2026 bhgv
 * EN: Shared player playback setup implementation; included in owner-thread dependency order.
 * RU: Shared player playback setup; подключается в порядке owner-thread зависимостей.
 */

    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    FVM_Object *clip = 0;
    FVM_Object *host_input = 0;
    FVM_Value host_value;
    FVM_DesktopInput input;
    FVM_DesktopAudio audio;
    FVM_DesktopPlaybackSession *control = navigation ? navigation->control : 0;
    FVM_DesktopFrameSession *frames = navigation ? navigation->frames : 0;
    FVM_DesktopWindow *window = 0;
#ifdef FVM_DESKTOP_GAME_INPUT
    FVM_SdlGameInput *game_input = 0;
#endif
#ifdef FVM_DESKTOP_RTMP_SESSIONS
    FVM_SdlMicrophone *microphone = 0;
#endif
#ifdef FVM_DESKTOP_V4L2_CAMERA
    FVM_LinuxCamera *camera = 0;
#endif
#ifdef FVM_DESKTOP_FILE_CHOOSER
    FVM_DesktopFiles *files = 0;
#endif
    FVM_SWFInfo info;
    FVM_SWFStageBounds bounds;
    FVM_RasterSurface surface;
    FVM_Affine viewport;
    FVM_ExecutionMode mode;
    size_t stream_count = 0;                        /* Validate root stream policy before native setup. */
    double authored, rate, width, height, period, next;
    double tail_deadline;                           /* Bound completion after scheduled final-frame visibility. */
    unsigned long ticks = 0, limit = options->frames;
    unsigned long presentations = 0, refreshes = 0; /* Count successful draws separately from timeline ticks. */
    int update_requested = 0;         /* Consume coalesced requests before presentation, preserving later requests. */
    unsigned int timer_callbacks = 0; /* Receive each active-loop poll's attempted delivery count. */
    unsigned long timer_wait = 0;     /* Cap SDL waiting at the nearest pending timer deadline. */
    int timers_pending = 0;           /* Receive the queue hint without retaining any managed state. */
    int status = 1, pinned = 0, input_pinned = 0;
    memset(&input, 0, sizeof(input));
    memset(&audio, 0, sizeof(audio));
    memset(&surface, 0, sizeof(surface));
    if (!checked(fvm_config_init(&config), "config", path))
    {
        goto cleanup;
    }
    if (!checked(fvm_runtime_create(&config, &runtime), "runtime", path))
    {
        goto cleanup;
    }
    if (!checked(fvm_context_create(runtime, &context), "context", path))
    {
        goto cleanup;
    }
    if (navigation && !checked(fvm_avm1_set_url_rooted(context, request_movie, navigation, 0), "movie loader", path))
    {
        goto cleanup;
    }
    if (navigation && !checked(
            fvm_swf_set_library_reader(context, navigation->initial_base, read_swf_library, navigation),
            "SWF library reader", path))
    {
        goto cleanup;
    }
    /* EN: Strict hardware requests fail before opening the movie/window.
     * RU: Явный GPU проверяется до загрузки фильма/создания окна. */
    if (options->renderer == FVM_STAGE3D_GLES3)
    {
        FVM_Stage3DRendererInfo renderer;
        renderer.struct_size = sizeof(renderer);
        if (!checked(fvm_stage3d_probe_renderer(options->renderer, &renderer), "3D probe", path) ||
            !renderer.hardware)
        {
            fprintf(stderr, "%s: requested GLES3 hardware unavailable; use --renderer auto or cpu\n", path);
            goto cleanup;
        }
    }
    /* EN: Select before SWF requests. RU: Выбор до запросов SWF. */
    if (!checked(fvm_stage3d_set_renderer(context, options->renderer), "Stage3D renderer", path))
    {
        goto cleanup;
    }
    if (!checked(fvm_stage3d_configure(context, FVM_STAGE3D_MAX_PLANES, 0), "Stage3D planes", path))
    {
        goto cleanup;
    }
    if (!checked(fvm_load_memory(context, bytes, length), "SWF load", path))
    {
        goto cleanup;
    }
    info.struct_size = sizeof(info);
    bounds.struct_size = sizeof(bounds);
    if (!checked(fvm_swf_info(context, &info), "SWF metadata", path))
    {
        goto cleanup;
    }
    /* EN: The CPU compositor has one explicit logical plane in the player.
     * The embedding API still starts at zero; never claim hardware decoding.
     * RU: У CPU-композитора плеера одна явная логическая плоскость.
     * API встраивания остаётся с нулём по умолчанию, без декларации HW. */
    if (info.version >= FVM_DESKTOP_STAGE_VIDEO_SWF_MIN &&
        !checked(fvm_stage_video_configure(context, FVM_DESKTOP_STAGE_VIDEO_PLANES),
                 "CPU StageVideo plane", path))
    {
        goto cleanup;
    }
    if (!checked(fvm_swf_stage_bounds(context, &bounds), "stage rectangle", path))
    {
        goto cleanup;
    }
    if (!checked(fvm_swf_stream_sound_count(context, &stream_count), "root stream validation", path))
    {
        goto cleanup;
    }
    if (!options->mute &&
        !checked(fvm_desktop_audio_validate(context),
                 "root audio policy (codecs/CRC, supported streams, no StartSound mix, prepared-source budget)",
                 path))
    {
        goto cleanup;
    }
    authored = (double)info.frame_rate_fixed8 / FVM_DESKTOP_FIXED8_UNIT;
    if (!fvm_desktop_rate(options, authored, &rate))
    {
        fprintf(stderr, "%s: invalid effective FPS (use --fps for zero-rate SWFs)\n", path);
        goto cleanup;
    }
    width = ((double)bounds.x_max - (double)bounds.x_min) / FVM_SWF_TWIPS_PER_PIXEL;
    height = ((double)bounds.y_max - (double)bounds.y_min) / FVM_SWF_TWIPS_PER_PIXEL;
    if (!(width > 0 && height > 0 && width <= FVM_DESKTOP_MAX_PIXELS && height <= FVM_DESKTOP_MAX_PIXELS))
    {
        fprintf(stderr, "%s: stage must fit 1..4096 pixels per dimension\n", path);
        goto cleanup;
    }
    surface.width = (unsigned int)width;
    if (surface.width < width)
    {
        ++surface.width;
    }
    surface.height = (unsigned int)height;
    if (surface.height < height)
    {
        ++surface.height;
    }
    surface.stride = surface.width * FVM_DESKTOP_RGBA_BYTES;
    surface.pixels = (unsigned char *)malloc(surface.stride * surface.height);
    if (!surface.pixels)
    {
        goto cleanup;
    }
    if (!checked(fvm_standard_install(context), "standard objects", path))
    {
        goto cleanup;
    }
    if (!checked(prepare_device_font(context, 0), "device font", path))
    {
        goto cleanup;
    }
    if (!checked(fvm_standard_keyboard_install(context), "Key polling namespace", path))
    {
        goto cleanup;
    }
    /* Mouse cursor methods start at SWF5; listener methods keep their own SWF6 gate. */
    if (info.version >= FVM_MOUSE_CURSOR_MIN_SWF_VERSION &&
        !checked(fvm_standard_mouse_install(context), "Mouse pointer namespace", path))
    {
        goto cleanup;
    }
    if (info.version >= FVM_SELECTION_MIN_SWF_VERSION &&
        !checked(fvm_standard_selection_install(context), "Selection MovieClip namespace", path))
    {
        goto cleanup;
    }
    /* Generic user events share no native Key/Mouse/Selection registration state. */
    if (info.version >= FVM_BROADCASTER_MIN_SWF_VERSION &&
        !checked(fvm_standard_broadcaster_install(context), "AsBroadcaster namespace", path))
    {
        goto cleanup;
    }
#ifdef FVM_DESKTOP_GAME_INPUT
    /* EN: Connect before scene import, so the first guest constructor can
     * enumerate devices. Managed/hidden sessions do not seize host controllers.
     * RU: Подключить до импорта сцены для конструктора гостя. Управляемые
     * и скрытые сеансы не захватывают контроллеры хоста. */
    if ((!frames || !frames->offscreen) && (!navigation || !navigation->managed))
    {
        FVM_Result opened = fvm_sdl_game_input_open(context, &game_input);
        if (opened == FVM_UNSUPPORTED)
        {
            fprintf(stderr, "%s: SDL GameInput unavailable: %s\n", path, SDL_GetError());
        }
        else if (!checked(opened, "SDL GameInput", path))
        {
            goto cleanup;
        }
    }
#endif
    if (!checked(fvm_swf_root_ex(context,
                                           (options->mute || stream_count) ? FVM_SWF_IMPORT_MUTE_ROOT_STREAMS : 0,
                                           &clip),
                 "scene import",
                 path))
    {
        goto cleanup;
    }
    /* [GC:] Pin the published root before any script/frame operation can collect it. */
    if (!checked(fvm_gc_pin(context, clip), "root pin", path))
    {
        goto cleanup;
    }
    pinned = 1;
    if (navigation)
    {
        navigation->root = clip;
        navigation->audio = &audio;
        if (!checked(
                fvm_movieclip_set_source(context, clip, navigation->initial_base, strlen(navigation->initial_base)),
                "source base",
                path))
        {
            goto cleanup;
        }
    }
    if (!checked(fvm_object_create(context, &host_input), "HostInput object", path))
    {
        goto cleanup;
    }
    /* [GC:] Keep the host-owned input object live even if a script replaces its global binding. */
    if (!checked(fvm_gc_pin(context, host_input), "HostInput pin", path))
    {
        goto cleanup;
    }
    input_pinned = 1;
    fvm_value_undefined(&host_value);
    host_value.type = FVM_VALUE_OBJECT;
    host_value.object = host_input;
    if (!checked(fvm_set_global(context, "HostInput", &host_value), "HostInput binding", path))
    {
        goto cleanup;
    }
    if (!checked(fvm_paired_preview_install(context, host_input), "movie debug input", path))
    {
        goto cleanup;
    }
    if (navigation && !checked(install_load_functions(context, navigation), "loader functions", path))
    {
        goto cleanup;
    }
    mode = options->mode;
    if (mode == FVM_DESKTOP_MODE_AUTO)
    {
        mode = fvm_jit_available() ? FVM_EXECUTION_JIT : FVM_EXECUTION_INTERPRETER;
    }
    if ((mode == FVM_EXECUTION_JIT || mode == FVM_EXECUTION_LEGACY_JIT) && !fvm_jit_available())
    {
        fprintf(stderr, "%s: requested JIT backend unavailable\n", path);
        goto cleanup;
    }
    if (!checked(fvm_execution_set_mode(context, mode, 0), "execution mode", path))
    {
        goto cleanup;
    }
#ifdef FVM_DESKTOP_STYX_CHANNELS
    if (!checked(fvm_styxrpc_local_channels(context), "private Styx channels", path) ||
        !checked(fvm_async_install(context), "async tasks", path))
    {
        goto cleanup;
    }
#endif
    if (!checked(fvm_stage_set_quality(context, options->quality), "quality", path))
    {
        goto cleanup;
    }
    memset(&viewport, 0, sizeof(viewport));
    viewport.xx = viewport.yy = 1;
    viewport.x0 = -(double)bounds.x_min / FVM_SWF_TWIPS_PER_PIXEL;
    viewport.y0 = -(double)bounds.y_min / FVM_SWF_TWIPS_PER_PIXEL;
    window = frames && frames->offscreen ? fvm_desktop_window_open_offscreen(surface.width, surface.height)
                                         : fvm_desktop_window_open(path, surface.width, surface.height);
    if (!window)
    {
        fprintf(stderr, "%s: cannot initialize presentation: %s\n", path, fvm_desktop_window_error());
        goto cleanup;
    }
    /* EN: Publish cursor capability before the first movie advance.
     * RU: Объявить возможности указателя до первого продвижения фильма. */
    if (!checked(fvm_desktop_window_bind_cursor(window, context), "cursor capability", path))
    {
        goto cleanup;
    }
    if (!checked(fvm_desktop_window_sync_stage(window, context), "stage viewport", path))
    {
        goto cleanup;
    }
    if ((!frames || !frames->offscreen) && (!navigation || !navigation->managed) &&
        !checked(fvm_player9_set_callback(context, desktop_player9_system, window), "system clipboard", path))
    {
        goto cleanup;
    }
#ifdef FVM_DESKTOP_FILE_CHOOSER
    if ((!frames || !frames->offscreen) && (!navigation || !navigation->managed))
    {
        FVM_DesktopHTTPData file_http;
        FVM_DesktopTransferFetch file_fetch;
        memset(&file_http, 0, sizeof(file_http));
        file_fetch = navigation ? data_http_backend(navigation, &file_http) : 0;
        if (!checked(fvm_desktop_files_install(context, window, file_fetch, &file_http.policy, &files),
                     "file chooser", path))
        {
            goto cleanup;
        }
    }
#endif
    if (navigation && navigation->background)
    {
        navigation->background->window = window;
        navigation->background->audio = &audio;
    }
    if (options->mute &&
        !checked(fvm_movieclip_set_sound_callback(context, muted_sound, &audio), "muted event sound", path))
    {
        goto cleanup;
    }
    if (!options->mute &&
        !checked(fvm_desktop_audio_open_loaded_policy(context,
                                                      clip,
                                                      &audio,
                                                      control && control->paused,
                                                      options->finite_mixed_tails || options->finite_audio_tails,
                                                      options->finite_audio_tails,
                                                      navigation && navigation->remaining),
                 "event audio (use --mute to disable)",
                 path))
    {
        goto cleanup;
    }
    if (!limit && (options->once || options->file_count > 1))
    {
        limit = info.frame_count;
    }
#ifdef FVM_DESKTOP_V4L2_CAMERA
    if (navigation && navigation->camera_device &&
        !checked(info.version >= FVM_DESKTOP_CAMERA_SWF_MIN ?
            fvm_linux_camera_open(context, navigation->camera_device, &camera) : FVM_UNSUPPORTED,
            "V4L2 camera (numbered YUYV capture device and SWF 6 or later required)", path))
    {
        goto cleanup;
    }
#endif
#ifdef FVM_DESKTOP_RTMP_SESSIONS
    if (navigation && navigation->microphone_device &&
        !checked(info.version >= FVM_SDL_MICROPHONE_SWF_MIN ?
            fvm_sdl_microphone_open(context, navigation->microphone_device, &microphone) : FVM_UNSUPPORTED,
            "SDL microphone (SWF 6 or later required)", path))
    {
        goto cleanup;
    }
#endif
    fprintf(stderr,
            "%s: SWF%u %ux%u source=%.6g fps effective=%.6g fps\n",
            path,
            info.version,
            surface.width,
            surface.height,
            authored,
            rate);
    period = FVM_DESKTOP_MILLISECONDS / rate;
    next = fvm_desktop_now();
    if (!checked(playback_observe(control, FVM_DESKTOP_PLAYBACK_READY, context, clip, path, ticks, presentations),
                 "playback control",
                 path) ||
        (control && !checked(playback_audio(context, clip, &audio, control), "initial controlled PCM", path)))
    {
        goto cleanup;
    }
    if (control && control->stopped)
    {
        *quit = 1;
    }
