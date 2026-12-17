/* Copyright (c) 2026 bhgv
 * EN: Keep the final image visible and drain the authorized audio tail.
 * RU: Удержать последний кадр и вывести разрешённый звуковой хвост.
 */

    /* Retain final-frame visibility, then finish authorized stream work within a native deadline. */
    tail_deadline = fvm_desktop_now();
    if (tail_deadline < next)
    {
        tail_deadline = next;
    }
    tail_deadline += FVM_DESKTOP_AUDIO_TAIL_MS;
    while (!*quit && !(navigation && navigation->pending) && !(control && control->paused))
    {
        int wait, pending = 0;
        double tail_now = fvm_desktop_now();
        if (!checked(fvm_script_sound_poll(context), "tail sound completion", path))
        {
            goto cleanup;
        }
        if (tail_now >= next)
        {
            if (!checked(fvm_desktop_audio_stream_pending(&audio, &pending), "stream tail observation", path))
            {
                goto cleanup;
            }
            if (!pending)
            {
                /* The device may have dequeued its last frame since the earlier completion poll. */
                if (!checked(fvm_script_sound_poll(context), "final sound completion", path) ||
                    !checked(fvm_desktop_audio_stream_pending(&audio, &pending), "restarted sound tail", path))
                {
                    goto cleanup;
                }
                if (!pending)
                {
                    break;
                }
            }
            if (tail_now >= tail_deadline)
            {
                checked(FVM_ERROR, "stream completion deadline exceeded", path);
                goto cleanup;
            }
        }
        /* Final-frame visibility must not postpone an embedding host's STOP command. */
        if (!checked(playback_observe(control, FVM_DESKTOP_PLAYBACK_TURN, context, clip, path, ticks, presentations),
                     "tail playback control",
                     path))
        {
            goto cleanup;
        }
        if (control && control->stopped)
        {
            *quit = 1;
            break;
        }
        if (control && control->paused)
        {
            break; /* The frame bound already completed; a paused tail need not delay return. */
        }
        wait = tail_now >= next ? FVM_DESKTOP_AUDIO_WAIT : (int)(next - fvm_desktop_now());
        if (control && control->policy.notify && wait > (int)FVM_DESKTOP_PLAYBACK_WAIT_MS)
        {
            wait = FVM_DESKTOP_PLAYBACK_WAIT_MS;
        }
        if (!fvm_desktop_window_active(window))
        {
            if (audio.device && !checked(fvm_desktop_audio_pause(&audio, 1), "tail background audio pause", path))
            {
                goto cleanup;
            }
        }
        else if (!checked(playback_audio(context, clip, &audio, control), "tail PCM queue", path))
        {
            goto cleanup;
        }
        if (audio.device && wait > FVM_DESKTOP_AUDIO_WAIT)
        {
            wait = FVM_DESKTOP_AUDIO_WAIT;
        }
        if (wait < 1)
        {
            wait = 1;
        }
        if (!fvm_desktop_window_events(window, wait))
        {
            *quit = 1;
        }
        if (!checked(fvm_desktop_window_status(window), "final window events", path))
        {
            goto cleanup;
        }
    }
    if (options->stats)
    {
        FVM_ExecutionStats stats;
        stats.struct_size = sizeof(stats);
        if (!checked(fvm_execution_get_stats(context, &stats), "execution statistics", path))
        {
            goto cleanup;
        }
        fprintf(stderr,
                "input_keys=%lu input_clicks=%lu sound_events=%lu sound_stops=%lu audio_device=%d "
                "audio_underruns=%d\n",
                input.key_presses,
                input.clicks,
                audio.events,
                audio.stops,
                audio.device != 0,
                SDL_AtomicGet(&audio.underruns));
        if (audio.composition)
        {
            FVM_SWFStreamMixInfo snapshot;
            FVM_SWFSoundMixQueueOriginInfo origin;
            snapshot.struct_size = sizeof(snapshot);
            if (!checked(fvm_desktop_audio_mix_info(&audio, &snapshot), "mixed clock snapshot", path))
            {
                goto cleanup;
            }
            origin = snapshot.origins;
            fprintf(stderr,
                    "audio_base_submitted=%.0f audio_base_dequeued=%.0f "
                    "audio_tail_submitted=%.0f audio_tail_dequeued=%.0f\n",
                    origin.base_submitted_frames,
                    origin.base_played_frames,
                    origin.tail_submitted_frames,
                    origin.tail_played_frames);
        }
        fprintf(stderr, "presentations=%lu refreshes=%lu\n", presentations, refreshes);
        fprintf(stderr,
                "frames=%lu native=%lu interpreter=%lu fallbacks=%lu\n",
                ticks,
                stats.native_entries,
                stats.interpreter_entries,
                stats.fallbacks);
    }
    status = 0;
