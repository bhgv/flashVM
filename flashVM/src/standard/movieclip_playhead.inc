/* Copyright (c) 2027 bhgv
 * EN: Select frames and apply timeline controls.
 * RU: Выбирать кадры и управлять воспроизведением.
 */


/* Compute and return playing. */
FVM_Result playing(FVM_Context *, FVM_Object *o, FVM_Value *out, bool enabled)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *data = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    data->properties.set("playing", number(enabled ? 1 : 0));
    fvm_value_undefined(out);
    return FVM_OK;
}


/* Compute and return play. */
FVM_Result play(FVM_Context *c, FVM_Object *o, unsigned int, const FVM_Value *, FVM_Value *v, void *)
{
    return playing(c, o, v, true);
}


/* Compute and return stop. */
FVM_Result stop(FVM_Context *c, FVM_Object *o, unsigned int, const FVM_Value *, FVM_Value *v, void *)
{
    return playing(c, o, v, false);
}


/* Compute and return seek. */
FVM_Result seek(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *out, bool play)
{
    if (!n)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *data = 0, *frames = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    r = private_object(data, "frames", frames);
    if (r != FVM_OK)
    {
        return r;
    }
    unsigned long total = 0;
    r = integer_field(data, "total", FVM_MOVIECLIP_MAX_FRAMES, total);
    if (r != FVM_OK || !total)
    {
        return FVM_INVALID_ARGUMENT;
    }
    double desired = 0;
    if (a[0].type == FVM_VALUE_STRING)
    {
        bool found = false;
        for (Slots::iterator i = frames->indexed.begin(); i != frames->indexed.end(); ++i)
        {
            if (i->second.type != FVM_VALUE_OBJECT)
            {
                return FVM_INVALID_ARGUMENT;
            }
            FVM_Value label;
            if (field(i->second.object, "label", label) == FVM_OK && label.type == FVM_VALUE_STRING)
            {
                int order = 0;
                r = fvm_string_order(label, a[0], order);
                if (r != FVM_OK)
                {
                    return r;
                }
                if (!order)
                {
                    desired = i->first;
                    found = true;
                    break;
                }
            }
        }
        if (!found)
        {
            return FVM_NOT_FOUND;
        }
    }
    else
    {
        r = args(c, n, a, 0, 1, desired);
        if (r != FVM_OK)
        {
            return r;
        }
        desired = std::floor(desired);
        if (desired < 1)
        {
            desired = 1;
        }
        if (desired > total)
        {
            desired = total;
        }
    }

    /* An AVM2 frame callback sees its original frame until it returns. */
    if (c->avm2_frame_phases && fvm_avm2_timeline_domain(data))
    {
        FVM_Value current;
        const bool same_frame = field(data, "frame", current) == FVM_OK &&
            current.type == FVM_VALUE_NUMBER && current.number == desired;
        const unsigned long deferred = same_frame ? 0 : static_cast<unsigned long>(desired);
        if (fvm_avm2::FramePhases::queue_script_seek(*c, *o, deferred, play))
        {
            if (same_frame)
            {
                data->properties.set("playing", number(play ? 1 : 0));
            }
            fvm_value_undefined(out);
            return FVM_OK;
        }
    }

    /* Publish navigation for host commands and the remaining MovieClip event paths. */
    r = fvm_movieclip_note_navigation(data);
    if (r != FVM_OK)
    {
        return r;
    }
    if (c->avm2_frame_phases)
    {
        r = fvm_avm2::FramePhases::project_enter_seek(*c, *o, *data, static_cast<unsigned long>(desired), play);
        if (r != FVM_OK)
        {
            return r;
        }
        FVM_Object *current = 0;
        if (state(o, current) != FVM_OK || current != data)
        {
            fvm_value_undefined(out);
            return FVM_OK;
        }
    }
    /* Computation / Вычисление и обновление состояния. */
    data->properties.set("frame", number(desired));
    data->properties.set("playing", number(play ? 1 : 0));
    data->properties.set("entered", number(0));
    if (c->avm2_frame_phases && fvm_avm2_timeline_domain(data))
    {
        fvm_avm2::FramePhases::request_seek(*c, *o);
    }
    fvm_value_undefined(out);
    return FVM_OK;
}


/* Compute and return goto play. */
FVM_Result goto_play(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *v, void *)
{
    return seek(c, o, n, a, v, true);
}


/* Compute and return goto stop. */
FVM_Result goto_stop(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *v, void *)
{
    return seek(c, o, n, a, v, false);
}


/* Compute and return step. */
FVM_Result step(FVM_Context *c, FVM_Object *o, FVM_Value *out, int delta)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *data = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    unsigned long frame = 0;
    r = integer_field(data, "frame", FVM_MOVIECLIP_MAX_FRAMES, frame);
    if (r != FVM_OK)
    {
        return r;
    }
    FVM_Value a = number((double)frame + delta);
    return seek(c, o, 1, &a, out, false);
}


/* Compute and return next. */
FVM_Result next(FVM_Context *c, FVM_Object *o, unsigned int, const FVM_Value *, FVM_Value *v, void *)
{
    return step(c, o, v, 1);
}


/* Compute and return previous. */
FVM_Result previous(FVM_Context *c, FVM_Object *o, unsigned int, const FVM_Value *, FVM_Value *v, void *)
{
    return step(c, o, v, -1);
}
