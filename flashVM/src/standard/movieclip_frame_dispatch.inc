/* Copyright (c) 2027 bhgv
 * EN: Snapshot frame actions and dispatch library initializers.
 * RU: Сохранять действия кадра и выполнять инициализаторы библиотеки.
 */


/* Capture independent frame actions by their zero-based ordinal, never map insertion order.
 * [GC:] Callers retain the vector through their native barrier or linked FrameScope roots.
 * Copying does not enter script; decoding/errors still occur at each block's execution turn. */
FVM_Result snapshot_frame_blocks(FVM_Context *c,
                                 FVM_Object *record,
                                 fvm_detail::vector<FVM_Value> &blocks,
                                 bool &segmented,
                                 FVM_ExecutionWorkScope &work)
{
    if (!record || record->owner != c)
    {
        return FVM_INVALID_ARGUMENT;
    }
    Properties::const_iterator entry = record->properties.find("segments");
    segmented = entry != record->properties.end();
    if (!segmented)
    {
        FVM_Value code;
        FVM_Result result = field(record, "code", code);
        if (result != FVM_OK)
        {
            return result;
        }
        blocks.push_back(code);
        return FVM_OK;
    }
    FVM_Object *segments = entry->second.type == FVM_VALUE_OBJECT ? entry->second.object : 0;
    if (!segments || segments->owner != c || segments->indexed.size() > FVM_MOVIECLIP_MAX_FRAME_BLOCKS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    /* Charge each ordinal before lookup/copy; holes and out-of-range keys cannot execute code. */
    for (unsigned long index = 0; index < segments->indexed.size(); ++index)
    {
        FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        Slots::const_iterator block = segments->indexed.find(index);
        if (block == segments->indexed.end())
        {
            return FVM_INVALID_ARGUMENT;
        }
        blocks.push_back(block->second);
    }
    return FVM_OK;
}


/* Snapshot scalar selectors and a borrowed managed code value before the first callback.
 * [GC:] The enclosing native barrier retains code even when callbacks replace its owner table. */
struct ClipActionCall
{
    unsigned long events; /* Captured single-record event mask. */
    unsigned int key;     /* Captured raw KeyPress selector. */
    FVM_Value code;       /* [GC:] Captured owned managed string, retained by the native barrier. */
};


/* Prepare bounded record metadata/hex before delivering the selected event bytecode. */
FVM_Result dispatch_clip_actions(
    FVM_Context *c, FVM_Object *clip, unsigned long event, unsigned int key, FVM_ExecutionWorkScope &work)
{
    FVM_Object *data = 0;
    FVM_Result r = state(clip, data);
    if (r != FVM_OK || static_art(clip))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (data->properties.find("clip_actions") == data->properties.end())
    {
        return FVM_OK;
    }
    FVM_Object *events = 0;
    r = private_object(data, "clip_actions", events);
    if (r != FVM_OK || events->owner != c || events->indexed.size() > FVM_SWF_CLIP_ACTION_MAX_RECORDS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned int version = 0;
    r = fvm_movieclip_movie_version(c, clip, &version);
    if (r != FVM_OK)
    {
        return r;
    }
    const unsigned long allowed = fvm_swf_clip_action_mask(version);
    for (Slots::const_iterator i = events->indexed.begin(); i != events->indexed.end(); ++i)
    {
        r = work.step();
        if (r != FVM_OK)
        {
            return r;
        }
    }
    /* [GC:] Capture every selector/code value before bytecode may seek or replace records. */
    fvm_detail::vector<ClipActionCall> snapshot;
    snapshot.reserve(events->indexed.size());
    unsigned long expected = 0, total = 0;
    for (Slots::const_iterator i = events->indexed.begin(); i != events->indexed.end(); ++i, ++expected)
    {
        if (i->first != expected || i->second.type != FVM_VALUE_OBJECT || !i->second.object ||
            i->second.object->owner != c)
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Object *record = i->second.object;
        unsigned long selector = 0;
        ClipActionCall call;
        r = integer_field(record, "events", FVM_SWF_CLIP_ACTION_KNOWN_MASK, call.events);
        if (r == FVM_OK)
        {
            r = integer_field(record, "key", FVM_SWF_CLIP_ACTION_MAX_KEY, selector);
        }
        if (r != FVM_OK || !call.events || (call.events & ~allowed) ||
            (!(call.events & FVM_CLIP_EVENT_KEY_PRESS) && selector) || record->indexed.size() != 1)
        {
            return FVM_INVALID_ARGUMENT;
        }
        call.key = (unsigned int)selector;
        Slots::const_iterator code = record->indexed.find(0);
        if (code == record->indexed.end() || code->second.type != FVM_VALUE_STRING)
        {
            return FVM_INVALID_ARGUMENT;
        }
        call.code = code->second;
        const size_t size = fvm_string_size(call.code);
        if (size % FVM_SWF_CLIP_ACTION_HEX_PER_BYTE ||
            size / FVM_SWF_CLIP_ACTION_HEX_PER_BYTE > FVM_MOVIECLIP_MAX_FRAME_ACTION_BYTES ||
            size / FVM_SWF_CLIP_ACTION_HEX_PER_BYTE > FVM_SWF_CLIP_ACTION_MAX_BYTES - total)
        {
            return FVM_INVALID_ARGUMENT;
        }
        total += (unsigned long)(size / FVM_SWF_CLIP_ACTION_HEX_PER_BYTE);
        for (size_t j = 0; j < size; ++j)
        {
            if (!(j % FVM_SWF_CLIP_ACTION_HEX_PER_BYTE))
            {
                r = work.step();
                if (r != FVM_OK)
                {
                    return r;
                }
            }
            const char ch = call.code.string[j];
            if (!((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f')))
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        snapshot.push_back(call);
    }
    const unsigned long eligible = FVM_CLIP_EVENT_MOUSE_MOVE | FVM_CLIP_EVENT_MOUSE_DOWN | FVM_CLIP_EVENT_MOUSE_UP |
                                   FVM_CLIP_EVENT_KEY_DOWN | FVM_CLIP_EVENT_KEY_UP;


    FVM_StageUpdateEventScope redraw(c, (event & eligible) != 0);
    for (size_t i = 0; i < snapshot.size(); ++i)
    {
        const ClipActionCall &call = snapshot[i];
        if (!(call.events & event) || (event == FVM_CLIP_EVENT_KEY_PRESS && call.key != key))
        {
            continue;
        }
        r = work.step();
        if (r != FVM_OK)
        {
            return r;
        }
        r = execute_frame_block(c, clip, call.code);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    return FVM_OK;
}


/* Run source-library init blocks before placement/frame actions, once per graph.
 * Progress is private context state, so transferred libraries initialize afresh.
 * A failed block is not retried: its script side effects cannot be rolled back. */
FVM_Result run_initializers(FVM_Context *c, FVM_Object *data, FVM_ExecutionWorkScope &work)
{
    if (data->properties.find("library") == data->properties.end())
    {
        return FVM_OK;
    }
    FVM_Value holder;
    FVM_Result r = field(data, "library", holder);
    if (r != FVM_OK)
    {
        return r;
    }
    if (holder.type == FVM_VALUE_UNDEFINED)
    {
        return FVM_OK;
    }
    if (holder.type != FVM_VALUE_OBJECT || !holder.object)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *library = holder.object;
    if (library->owner != c)
    {
        return FVM_INVALID_ARGUMENT;
    }
    /* Imported graphs from earlier versions contain no initializer metadata. */
    if (library->properties.find("initializers") == library->properties.end())
    {
        return FVM_OK;
    }
    r = field(library, "initializers", holder);
    if (r != FVM_OK || holder.type == FVM_VALUE_UNDEFINED)
    {
        return r;
    }
    if (holder.type != FVM_VALUE_OBJECT || !holder.object)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *initializers = holder.object;
    if (initializers->owner != c || initializers->indexed.size() > FVM_MOVIECLIP_MAX_INITIALIZER_BLOCKS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (library->swf_initializer_running)
    {
        return FVM_OK;
    }
    FVM_Value source;
    r = field(library, "root", source);
    if (r != FVM_OK || source.type != FVM_VALUE_OBJECT || !source.object || source.object->owner != c ||
        source.object->resource_kind != CLIP)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned long first = library->swf_initializer_next;
    const unsigned long count = (unsigned long)initializers->indexed.size();
    /* Completed libraries do not copy or charge already consumed blocks on later ticks.
     * Progress never rewinds when a host replaces/shrinks private initializer metadata. */
    if (first >= count)
    {
        return FVM_OK;
    }


    /* Restore the reentry guard on every interpreter/exception/OOM result. */
    struct InitScope
    {
        FVM_Object *library; /* Source library protected by the owning clip's roots. */


        /* Enter a source-library initializer sequence. */
        explicit InitScope(FVM_Object *value) : library(value)
        {
            library->swf_initializer_running = true;
        }


        /* Leave initialization on success or failure. */
        ~InitScope()
        {
            library->swf_initializer_running = false;
        }
    } scope(library);

    /* [GC:] The outer tick barrier retains copied code and the captured source root.
     * Only the remaining dense ordinal suffix is prepared; callbacks cannot replace this batch. */
    fvm_detail::vector<FVM_Value> blocks;
    for (unsigned long index = first; index < count; ++index)
    {
        r = work.step();
        if (r != FVM_OK)
        {
            return r;
        }
        Slots::const_iterator block = initializers->indexed.find(index);
        if (block == initializers->indexed.end())
        {
            return FVM_INVALID_ARGUMENT;
        }
        blocks.push_back(block->second);
    }
    for (size_t offset = 0; offset < blocks.size(); ++offset)
    {
        r = work.step();
        if (r != FVM_OK)
        {
            return r;
        }
        /* Commit attempt progress before decode/execution: failures must not replay side effects. */
        library->swf_initializer_next = first + (unsigned long)offset + 1;
        r = execute_frame_block(c, source.object, blocks[offset]);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    return FVM_OK;
}
