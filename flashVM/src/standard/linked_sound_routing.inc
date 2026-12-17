/* Copyright (c) 2026 bhgv
 * EN: Compose MovieClip audio routing on the owner and send numeric updates to the mixer.
 * RU: Расчёт матрицы звука MovieClip у владельца и передача числовых изменений микшеру.
 */


/* EN: Apply upper's output matrix to the current lower gains in place.
 * RU: Применить выходную матрицу upper к текущим коэффициентам lower. */
void multiply_routing(const double *upper, double *lower)
{
    const double coefficients[] = {
        upper[FVM_SCRIPT_SOUND_LL] * lower[FVM_SCRIPT_SOUND_LL] +
            upper[FVM_SCRIPT_SOUND_LR] * lower[FVM_SCRIPT_SOUND_RL],
        upper[FVM_SCRIPT_SOUND_LL] * lower[FVM_SCRIPT_SOUND_LR] +
            upper[FVM_SCRIPT_SOUND_LR] * lower[FVM_SCRIPT_SOUND_RR],
        upper[FVM_SCRIPT_SOUND_RL] * lower[FVM_SCRIPT_SOUND_LL] +
            upper[FVM_SCRIPT_SOUND_RR] * lower[FVM_SCRIPT_SOUND_RL],
        upper[FVM_SCRIPT_SOUND_RL] * lower[FVM_SCRIPT_SOUND_LR] +
            upper[FVM_SCRIPT_SOUND_RR] * lower[FVM_SCRIPT_SOUND_RR]};
    /* Leave room for mixing signed-16 inputs even with a very deep gain cascade. */
    const double limit = DBL_MAX / (4.0 * FVM_SWF_SOUND_SIGN_RANGE);
    for (unsigned int i = 0; i < FVM_SCRIPT_SOUND_MATRIX_SIZE; ++i)
    {
        const double value = coefficients[i];
        lower[i] = value > limit ? limit : value < -limit ? -limit : value == value ? value : 0;
    }
}


/* [GC:] EN: Convert one stored profile into a mixer matrix without invoking script.
 * RU: Вычислить матрицу микшера по сохранённому профилю без вызова сценария. */
void profile_gains(FVM_Object *profile, double *gains)
{
    if (exact_profile(profile))
    {
        const double volume = profile->indexed[ExactVolume].number;
        const double limit = DBL_MAX / (4.0 * FVM_SWF_SOUND_SIGN_RANGE);
        for (unsigned int i = 0; i < FVM_SCRIPT_SOUND_MATRIX_SIZE; ++i)
        {
            const double gain = volume * profile->indexed[ExactVolume + 1 + i].number;
            gains[i] = gain >= -limit && gain <= limit ? gain : 0;
        }
        return;
    }
    FVM_ScriptSoundRequest request = {};
    read_transform(profile, request);
    fvm_script_sound_gains(request.volume, request.transform, gains);
}


/* [GC:] EN: Apply enclosing clip matrices to four in-place gains from leaf to root.
 * RU: Применить к четырём коэффициентам матрицы предков от листа к корню. */
void apply_parents(FVM_Object *clip, double *gains)
{
    FVM_Object *owner = fvm_movieclip_storage::parent(clip);
    for (unsigned int depth = 1; owner && owner->owner == clip->owner &&
         depth < FVM_MOVIECLIP_ROOT_MAX_ANCESTORS; ++depth)
    {
        if (FVM_Object *profile = clip_profile(owner))
        {
            double upper[FVM_SCRIPT_SOUND_MATRIX_SIZE];
            profile_gains(profile, upper);
            multiply_routing(upper, gains);
        }
        owner = fvm_movieclip_storage::parent(owner);
    }
}


/* [GC:] EN: Start with request's local routing and apply the enclosing MovieClip profiles.
 * RU: Применить профили предков MovieClip к локальной матрице запроса. */
void effective_routing(FVM_Object *clip, FVM_ScriptSoundRequest &request)
{
    request.has_effective_gains = 1;
    if (FVM_Object *local = clip_profile(clip))
    {
        profile_gains(local, request.effective_gains);
    }
    else
    {
        fvm_script_sound_gains(request.volume, request.transform, request.effective_gains);
    }
    apply_parents(clip, request.effective_gains);
}



/* [GC:] EN: Collect numeric updates for active scope identities in the clip
 * subtree. The inherited matrix already includes this clip's transform.
 * RU: Собрать числовые изменения известных областей поддерева. inherited
 * уже учитывает матрицу текущего клипа. */
void append_routing(FVM_Object *clip, const double *inherited, unsigned int depth,
    fvm_detail::vector<FVM_ScriptSoundRouting> &updates)
{
    using namespace fvm_movieclip_storage;
    if (clip->sound_scope)
    {
        FVM_ScriptSoundRouting entry;
        entry.scope = clip->sound_scope;
        std::memcpy(entry.gains, inherited, sizeof(entry.gains));
        updates.push_back(entry);
    }
    FVM_Object *data = 0, *children = 0;
    if (depth == FVM_MOVIECLIP_ROOT_MAX_ANCESTORS || state(clip, data) != FVM_OK ||
        private_object(data, "children", children) != FVM_OK)
    {
        return;
    }
    for (Slots::const_iterator i = children->indexed.begin(); i != children->indexed.end(); ++i)
    {
        FVM_Object *child = i->second.type == FVM_VALUE_OBJECT ? i->second.object : 0;
        if (!child || child->owner != clip->owner || parent(child) != clip)
        {
            continue;
        }
        if (FVM_Object *profile = clip_profile(child))
        {
            double combined[FVM_SCRIPT_SOUND_MATRIX_SIZE];
            profile_gains(profile, combined);
            multiply_routing(inherited, combined);
            append_routing(child, combined, depth + 1, updates);
        }
        else
        {
            append_routing(child, inherited, depth + 1, updates);
        }
    }
}
