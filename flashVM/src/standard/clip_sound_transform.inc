/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep an exact stereo profile for AS3 clips alongside the legacy percent view.
 * RU: Сохранять точную стереоматрицу клипов AS3 вместе с процентами AVM1.
 */


/* [GC:] EN: Copy local volume and four coefficients, excluding parent routing.
 * RU: Скопировать локальную громкость и четыре коэффициента без матрицы предка. */
void read_clip_transform(FVM_Object &clip, double *values)
{
    FVM_Object *profile = clip_profile(&clip);
    for (unsigned int i = 0; i <= FVM_SCRIPT_SOUND_MATRIX_SIZE; ++i)
    {
        if (profile)
        {
            values[i] = exact_profile(profile) ? profile->indexed[ExactVolume + i].number :
                profile->indexed[VOLUME + i].number / FVM_SCRIPT_SOUND_GAIN_MAX;
        }
        else
        {
            values[i] = !i || i == 1 + FVM_SCRIPT_SOUND_LL || i == 1 + FVM_SCRIPT_SOUND_RR ? 1 : 0;
        }
    }
}


/* [GC:] EN: Allocate the full replacement before changing the clip. Send a single
 * numeric update covering all allocated descendant scopes, then commit on success.
 * RU: Подготовить замену до изменения клипа. Передать одно числовое обновление
 * для областей потомков и сохранить параметры только при успехе. */
FVM_Result write_clip_transform(FVM_Object &clip, const double *values)
{
    using namespace fvm_movieclip_storage;
    FVM_Context *context = clip.owner;
    FVM_Object *data = 0, *profile = 0;
    if (state(&clip, data) != FVM_OK || context->movieclip_sound_busy)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ScriptSoundRequest request = {};
    request.operation = FVM_SCRIPT_SOUND_TRANSFORM;
    FVM_Result result = scope(context, &clip, request);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_NativeCallGuard guard(context);
    result = fvm_object_create(context, &profile);
    if (result != FVM_OK)
    {
        return result;
    }
    profile->indexed[ExactActive] = number(1);
    for (unsigned int i = 0; i <= FVM_SCRIPT_SOUND_MATRIX_SIZE; ++i)
    {
        profile->indexed[ExactVolume + i] = number(values[i]);
        profile->indexed[VOLUME + i] = number(percentage(values[i] * FVM_SCRIPT_SOUND_GAIN_MAX, 0));
    }
    Properties::iterator entry = data->properties.find(profile_key);
    if (entry == data->properties.end())
    {
        data->properties[profile_key] = object(0);
        entry = data->properties.find(profile_key);
    }
    if (context->script_sound_callback)
    {
        read_transform(profile, request);
        request.has_effective_gains = 1;
        profile_gains(profile, request.effective_gains);
        apply_parents(&clip, request.effective_gains);
        fvm_detail::vector<FVM_ScriptSoundRouting> updates;
        append_routing(&clip, request.effective_gains, 1, updates);
        request.routing = updates.begin();
        request.routing_count = updates.size();
        result = fvm_linked_sound_deliver(context, &clip, request);
    }
    if (result == FVM_OK)
    {
        entry->second = object(profile);
    }
    return result;
}
