/* Copyright (c) 2026 bhgv
 * EN: Shared player playback cleanup implementation; included in owner-thread dependency order.
 * RU: Shared player playback cleanup; подключается в порядке owner-thread зависимостей.
 */
cleanup:
#ifdef FVM_DESKTOP_GAME_INPUT
    fvm_sdl_game_input_close(game_input);
#endif
#ifdef FVM_DESKTOP_RTMP_SESSIONS
    fvm_sdl_microphone_close(microphone);
#endif
#ifdef FVM_DESKTOP_V4L2_CAMERA
    fvm_linux_camera_close(camera);
#endif
#ifdef FVM_DESKTOP_FILE_CHOOSER
    fvm_desktop_files_close(files);
#endif
    if (navigation && navigation->background)
    {
        navigation->background->window = 0;
        navigation->background->audio = 0;
    }
    if (context)
    {
        discard_requests(context, navigation);
    }
    if (navigation)
    {
        navigation->audio = 0; /* Never retain a pointer to this play_bytes stack frame. */
    }
    /* Release authored and linked sound registrations before audio userdata cleanup. */
    if (context && clip)
    {
        fvm_movieclip_set_sound_callback(context, 0, 0);
        fvm_script_sound_set_callback(context, 0, 0);
        fvm_sound_analysis_set(context, 0, 0);
    }
    fvm_desktop_audio_close(&audio);
    fvm_desktop_window_close(window);
    free(surface.pixels);
    /* [GC:] End the host root before destroying its context; no borrowed pointer escapes. */
    if (input_pinned)
    {
        fvm_gc_unpin(context, host_input);
    }
    if (pinned)
    {
        fvm_gc_unpin(context, clip);
    }
    if (context)
    {
        fvm_context_destroy(context);
    }
#ifdef FVM_DESKTOP_RTMP_SESSIONS
    if (navigation)
    {
        fvm_desktop_rtmp_sessions_destroy(navigation->rtmp_sessions);
        navigation->rtmp_sessions = 0;
    }
#endif
    if (runtime)
    {
        fvm_runtime_destroy(runtime);
    }
    return status;
