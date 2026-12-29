/* Copyright (c) 2026 bhgv
 * EN: Allocate playback control and retire the playback context before transport teardown.
 * RU: Создать управление плеером и освободить контекст до закрытия транспорта.
 */


/* EN/RU: See flashvm/styxrpc_playback.h. / См. flashvm/styxrpc_playback.h. */
FVM_Result fvm_styxrpc_playback_create(const FVM_StyxRpcPlaybackSpec *spec, FVM_StyxRpcPlayback **out)
{
    FVM_StyxRpcPlayback *playback;
    StyxRpcControlSpec control;
    if (!spec || !spec->runtime || !spec->upload_limit || !out ||
        (spec->mode != FVM_EXECUTION_MANUAL && spec->mode != FVM_EXECUTION_INTERPRETER &&
         spec->mode != FVM_EXECUTION_JIT && spec->mode != FVM_EXECUTION_LEGACY_JIT))
    {
        return FVM_INVALID_ARGUMENT;
    }
    playback = calloc(1, sizeof(*playback));
    if (!playback)
    {
        return FVM_OUT_OF_MEMORY;
    }
    playback->spec = *spec;
    control.context = playback;
    control.upload_limit = spec->upload_limit;
    control.upload = upload;
    control.command = command;
    control.status = fvm_styxrpc_playback_snapshot;
    if (styxrpc_control_create(&control, &playback->control) != STYXRPC_OK)
    {
        free(playback);
        return FVM_INVALID_ARGUMENT;
    }
    styxrpc_control_set_sources(playback->control, fvm_styxrpc_playback_sources);
    playback->slot = styxrpc_module_slot_create(playback->control);
    if (!playback->slot)
    {
        styxrpc_control_destroy(playback->control);
        free(playback);
        return FVM_OUT_OF_MEMORY;
    }
    *out = playback;
    return FVM_OK;
}


/* EN/RU: See flashvm/styxrpc_playback.h. / См. flashvm/styxrpc_playback.h. */
StyxRpcControl *fvm_styxrpc_playback_control(FVM_StyxRpcPlayback *playback)
{
    return playback ? playback->control : NULL;
}


/* EN/RU: See flashvm/styxrpc_playback.h. / См. flashvm/styxrpc_playback.h. */
StyxRpcModuleSlot *fvm_styxrpc_playback_slot(FVM_StyxRpcPlayback *playback)
{
    return playback ? playback->slot : NULL;
}


/* EN/RU: See playback_clock.h. / См. playback_clock.h. */
int fvm_styxrpc_playback_scene(FVM_StyxRpcPlayback *playback, FVM_Context **context, FVM_Object **root)
{
    if (!playback || !playback->root || !context || !root)
    {
        return 0;
    }
    *context = playback->context;
    *root = playback->root;
    return 1;
}


/* EN/RU: See playback_internal.h. / См. playback_internal.h. */
void fvm_styxrpc_playback_retire_movie(FVM_StyxRpcPlayback *playback)
{
    if (playback && playback->context)
    {
        fvm_styxrpc_player_activate(playback->slot, NULL);
        fvm_debug_tasks_cancel(playback->debug_tasks);
        fvm_attached_scene_clear(&playback->debug.scene);
        dispose_movie(playback->context, playback->movies, playback->script);
        playback->context = NULL;
        playback->root = NULL;
        playback->movies = NULL;
        playback->script = NULL;
    }
}


/* EN/RU: See flashvm/styxrpc_playback.h. / См. flashvm/styxrpc_playback.h. */
void fvm_styxrpc_playback_destroy(FVM_StyxRpcPlayback *playback)
{
    if (playback)
    {
        fvm_styxrpc_playback_retire_movie(playback);
        fvm_debug_tasks_destroy(playback->debug_tasks);
        styxrpc_module_slot_destroy(playback->slot);
        styxrpc_control_destroy(playback->control);
        free(playback->project);
        free(playback->swf);
        {
            unsigned int i;
            for (i = 0; i < playback->map_count; ++i)
            {
                free(playback->maps[i].pair);
            }
        }
        free(playback->reload_project);
        free(playback->reload_bytes);
        free(playback);
    }
}
