/* Copyright (c) 2027 bhgv
 * EN: Define frames, dispatch clip actions and advance playback.
 * RU: Определять кадры, передавать события и продвигать воспроизведение.
 */


/* [GC:] Define movieclip frame. */
extern "C" FVM_Result fvm_movieclip_define_frame(
    FVM_Context *c, FVM_Object *o, unsigned int frame, const char *label, const void *actions, size_t size)
{
    if (!c || !o || o->owner != c || (!actions && size) || size > FVM_MOVIECLIP_MAX_FRAME_ACTION_BYTES)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_Object *data = 0, *frames = 0;
        FVM_Result r = state(o, data);
        if (r != FVM_OK)
        {
            return r;
        }
        unsigned long total = 0;
        r = integer_field(data, "total", FVM_MOVIECLIP_MAX_FRAMES, total);
        if (r != FVM_OK || frame < 1 || frame > total)
        {
            return FVM_INVALID_ARGUMENT;
        }
        unsigned char empty = 0;
        const unsigned char *bytes = size ? (const unsigned char *)actions : &empty;
        size_t count = size ? size : 1;
        FVM_AVM1Info info;
        info.struct_size = sizeof(info);
        r = fvm_avm1_inspect(bytes, count, &info);
        if (r != FVM_OK)
        {
            return r;
        }
        r = private_object(data, "frames", frames);
        if (r != FVM_OK)
        {
            return r;
        }
        FVM_Object *record = 0;
        r = fvm_object_create(c, &record);
        if (r != FVM_OK)
        {
            return r;
        }
        fvm_detail::vector<char> code;
        const char *digits = "0123456789abcdef";
        for (size_t i = 0; i < count; ++i)
        {
            code.push_back(digits[bytes[i] >> 4]);
            code.push_back(digits[bytes[i] & 15]);
        }
        code.push_back(0);
        FVM_Value v;
        fvm_value_string(&v, code.begin());
        r = fvm_object_set(c, record, "code", &v);
        if (r != FVM_OK)
        {
            return r;
        }
        fvm_value_string(&v, label ? label : "");
        r = fvm_object_set(c, record, "label", &v);
        if (r != FVM_OK)
        {
            return r;
        }
        /* [GC:] Replacing actions must retain a valid imported frame's sound-list identity.
         * The old record roots the table until the fully prepared replacement is published. */
        Slots::const_iterator previous = frames->indexed.find(frame);
        if (previous != frames->indexed.end() && previous->second.type == FVM_VALUE_OBJECT && previous->second.object &&
            previous->second.object->owner == c)
        {
            Properties::const_iterator sounds = previous->second.object->properties.find("sounds");
            if (sounds != previous->second.object->properties.end())
            {
                record->properties["sounds"] = sounds->second;
            }
        }
        /* Prepare a missing reentry field before publishing the frame: adding it can fail.
         * Existing scalar slots need no new map and can be assigned after publication. */
        FVM_Value current;
        const bool reenter = field(data, "frame", current) == FVM_OK && current.number == frame;
        Properties::iterator entered = data->properties.find("entered");
        const bool staged_state = reenter && entered == data->properties.end();
        Properties next_state;
        if (staged_state)
        {
            next_state = data->properties;
            next_state["entered"] = number(FVM_MOVIECLIP_FRAME_PENDING);
        }
        frames->indexed[frame] = object(record);
        /* Re-enter once; nothing after frame publication can allocate or fail. */
        if (staged_state)
        {
            data->properties.swap(next_state);
        }
        else if (reenter)
        {
            entered->second = number(FVM_MOVIECLIP_FRAME_PENDING);
        }
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* Explicit clip-action delivery never changes host input state or selects a scene target. */
extern "C" FVM_Result
fvm_movieclip_dispatch_clip_actions(FVM_Context *c, FVM_Object *clip, unsigned long event, unsigned int key)
{
    if (!c || !clip || clip->owner != c || c->destroying || c->gc_collecting || c->gc_releasing ||
        c->movieclip_sound_busy || !event || (event & (event - 1)) || (event & ~FVM_SWF_CLIP_ACTION_KNOWN_MASK) ||
        key > FVM_SWF_CLIP_ACTION_MAX_KEY || (event != FVM_CLIP_EVENT_KEY_PRESS && key))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_Object *data = 0;
        FVM_Result r = state(clip, data);
        if (r != FVM_OK || static_art(clip))
        {
            return FVM_INVALID_ARGUMENT;
        }
        unsigned int version = 0;
        r = fvm_movieclip_movie_version(c, clip, &version);
        if (r != FVM_OK)
        {
            return r;
        }
        if (event & ~fvm_swf_clip_action_mask(version))
        {
            return FVM_UNSUPPORTED;
        }


        /* [GC:] Preserve all raw scene/record values through bytecode and native callbacks. */
        FVM_NativeCallGuard guard(c);


        FVM_ExecutionWorkScope work(c);
        r = work.step();
        return r == FVM_OK ? dispatch_clip_actions(c, clip, event, key, work) : r;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* Compute and return movieclip advance. */
/* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
extern "C" FVM_Result fvm_movieclip_advance(FVM_Context *c, FVM_Object *o, unsigned int ticks)
/* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
{ /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (!c || !o || o->owner != c || c->destroying || c->gc_collecting || c->gc_releasing || c->movieclip_sound_busy ||
        c->avm2_running || c->avm2_loading ||
        ticks > FVM_MOVIECLIP_MAX_TICKS_PER_CALL)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return FVM_INVALID_ARGUMENT;
    }
    /* [GC:] Сохраняем корректное состояние сборщика при исключениях. */
    try
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    {


        /* [GC:] Защищаем время выполнения нативного обработчика от повторного входа в сборщик. */
        FVM_NativeCallGuard guard(c);


        /* All requested ticks and nested AVM1 callbacks consume the same outer work budget. */
        FVM_ExecutionWorkScope work(c);
        /* [GC:] Обходим корни, ссылки или записи кучи в этой фазе сборки. */
        for (unsigned int i = 0; i < ticks; ++i)
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
        { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            if (c->player9_system_paused)
            {
                return fvm_avm1_poll_connections(c, 0);
            }
            FVM_Result r = fvm_async_tasks_exchange(c, true);
            if (r != FVM_OK)
            {
                return r;
            }
            fvm_detail::vector<FVM_Object *> roots;
            fvm_movieclip_levels::snapshot(c, o, roots);
            FVM_NativeCallGuard *root_guard = c->avm2_domains ? &guard : 0;
            fvm_detail::vector<FVM_Value> levels;
            if (root_guard)
            {
                /* [GC:] The level list can change during an AVM2 safe point.
                 * RU: Список уровней может измениться в безопасной точке AVM2. */
                levels.reserve(roots.size());
                for (size_t j = 0; j < roots.size(); ++j)
                {
                    levels.push_back(object(roots[j]));
                }
            }
            FVM_ValueVectorRootScope level_roots(root_guard ? c : 0, levels);
            FVM_ObjectRootScope tick_root(root_guard ? c : 0, o);
            fvm_avm2::FramePhases phases(root_guard ? c : 0, work, guard);
            FVM_Object *scene = fvm_avm2::presented_scene(c, o);
            r = phases.begin(*scene, roots);
            if (r == FVM_OK)
            {
                scene = fvm_avm2::presented_scene(c, o);
                r = advance(c, scene, 0, work, root_guard, phases);
            }
            for (size_t j = 0; j < roots.size() && r == FVM_OK; ++j)
            {
                r = advance(c, roots[j], 0, work, root_guard, phases);
            }
            if (r == FVM_OK && root_guard)
            {
                scene = fvm_avm2::presented_scene(c, o);
                r = phases.finish(*scene, roots);
                if (r == FVM_OK)
                {
                    /* [GC:] One controller event batch per tick, never on a load-only projection.
                     * RU: Одна пачка событий контроллера за тик, не при одной лишь загрузке. */
                    FVM_NativeCallGuard::RootedRegion rooted(guard);
                    r = fvm_avm2::frame_game_input_changes(c, work);
                }
            }
            fvm_async_tasks_exchange(c, false);
            /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
            if (r != FVM_OK)
            { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
                return r;
            }
            r = fvm_avm1_poll_connections(c, 0);
            if (r != FVM_OK)
            {
                return r;
            }
            if (c->player9_system_paused)
            {
                return FVM_OK;
            }
            if (!c->avm2_loads.empty())
            {
                FVM_ObjectRootScope retained(c, o);
                FVM_NativeCallGuard::RootedRegion rooted(guard);
                r = fvm_avm2::pump_loader(c, work);
                if (r != FVM_OK)
                {
                    return r;
                }
            }
            /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
        }
        /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return FVM_OK;
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    }
    /* [GC:] Сохраняем корректное состояние сборщика при исключениях. */
    catch (const std::bad_alloc &)
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return FVM_OUT_OF_MEMORY;
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    }
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
}
