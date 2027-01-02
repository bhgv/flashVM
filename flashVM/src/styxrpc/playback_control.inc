/* Copyright (c) 2027 bhgv
 * EN: Standard playback control transactions on the owner.
 * RU: Стандартные операции управления воспроизведением у владельца.
 */

/* [ASINC] EN: Apply a recognized command between owner activations.
 * RU: Применить распознанную команду между активациями владельца. */
static int apply_command(void *data, StyxRpcControlCommand what)
{
    FVM_StyxRpcPlayback *playback = data;
    if (!playback->context || playback->debug.sample.stopped)
    {
        return 0;
    }
    switch (what)
    {
    case STYXRPC_CONTROL_PAUSE:
        if (playback->state == PLAYBACK_FAILED)
        {
            return 0;
        }
        playback->state = PLAYBACK_PAUSED;
        return 1;
    case STYXRPC_CONTROL_DEBUG:
        playback->state = PLAYBACK_PAUSED;
        if (playback->spec.debug)
        {
            playback->last = playback->spec.debug(playback->spec.host, playback->context);
            if (playback->last != FVM_OK)
            {
                return 0;
            }
        }
        playback->last = fvm_styxrpc_debug_attach(playback);
        if (playback->last != FVM_OK)
        {
            return 0;
        }
        if (playback->debug.scene_supported)
        {
            capture_debug_movie(playback);
        }
        playback->state = PLAYBACK_DEBUG;
        return 1;
    case STYXRPC_CONTROL_RESTART:
        playback->last = prepare(playback, playback->swf, playback->size, playback->project);
        if (playback->last != FVM_OK)
        {
            return 0;
        }
        break;
    case STYXRPC_CONTROL_START:
        if (playback->state == PLAYBACK_RUNNING)
        {
            return 1;
        }
        if (playback->state == PLAYBACK_FAILED)
        {
            return 0;
        }
        break;
    default:
        return 0;
    }
    playback->state = PLAYBACK_RUNNING;
    ++playback->schedule;
    return playback->defer_command_tick || fvm_styxrpc_playback_tick(playback, PLAYBACK_FIRST_TICK) == FVM_OK;
}


/* EN: Publish accepted state transitions without broadcasting input/ticks.
 * RU: Публиковать принятые переходы состояния, не такты или ввод. */
static int command(void *data, StyxRpcControlCommand what)
{
    FVM_StyxRpcPlayback *playback = data;
    int before = playback->state;
    int accepted = apply_command(data, what);
    if (before != playback->state || (accepted && what == STYXRPC_CONTROL_RESTART))
    {
        styxrpc_control_notice(playback->control);
        styxrpc_control_movie_notice(playback->control);
    }
    return accepted;
}
