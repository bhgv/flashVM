/* Copyright (c) 2027 bhgv
 * EN: Expose frame control and execute a selected frame in the caller scope.
 * RU: Управлять кадрами и выполнять выбранный кадр в области вызывающего кода.
 */


/* Apply timeline controls through built-in operations rather than replaceable method properties. */
FVM_Result fvm_movieclip_frame_control(
    FVM_Context *c, FVM_Object *clip, FVM_ExecutionFrame command, const FVM_Value *frame, int enabled)
{
    if (!c || !clip || clip->owner != c)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {


        /* [GC:] Native seek/state updates cannot collect through host conversion callbacks. */
        FVM_NativeCallGuard guard(c);
        FVM_Value ignored;
        if (command == FVM_EXEC_NEXT_FRAME)
        {
            return next(c, clip, 0, 0, &ignored, 0);
        }
        if (command == FVM_EXEC_PREVIOUS_FRAME)
        {
            return previous(c, clip, 0, 0, &ignored, 0);
        }
        if (command == FVM_EXEC_PLAY || command == FVM_EXEC_STOP)
        {
            return playing(c, clip, &ignored, command == FVM_EXEC_PLAY);
        }
        if (command != FVM_EXEC_GOTO_FRAME || !frame)
        {
            return FVM_INVALID_ARGUMENT;
        }
        return seek(c, clip, 1, frame, &ignored, enabled != 0);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* Identify the retained builtin class prototype without allocation or script lookup. */
bool fvm_movieclip_is_class_prototype(FVM_Object *clip)
{
    FVM_Object *data = 0;
    if (state(clip, data) != FVM_OK)
    {
        return false;
    }
    /* Read private state without allocating a temporary key or invoking script. */
    for (Properties::iterator entry = data->properties.begin(); entry != data->properties.end(); ++entry)
    {
        if (entry->first.size() == sizeof(FVM_MOVIECLIP_CLASS_PROTOTYPE_KEY) - 1 &&
            std::memcmp(entry->first.data(),
                        FVM_MOVIECLIP_CLASS_PROTOTYPE_KEY,
                        sizeof(FVM_MOVIECLIP_CLASS_PROTOTYPE_KEY) - 1) == 0)
        {
            return entry->second.type == FVM_VALUE_BOOLEAN && entry->second.boolean;
        }
    }
    return false;
}


/* Project the builtin class prototype as Object while real clips retain display paths. */
FVM_Result fvm_movieclip_reference_string(FVM_Context *c, FVM_Object *clip, FVM_Value *out)
{
    if (!c || !clip || clip->owner != c || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (c->swf_loaded && fvm_movieclip_is_class_prototype(clip))
    {
        return fvm_value_string(out, "[object Object]");
    }
    return display_path(c, clip, out, false);
}


/* [GC:] Retain every selected block and receiver while nested frame calls execute script. */
FVM_Result fvm_movieclip_call_frame(FVM_Context *c, FVM_Object *clip, const FVM_Value &argument)
{
    if (!c || !clip || clip->owner != c || c->script_depth >= FVM_MOVIECLIP_CALL_FRAME_MAX_DEPTH)
    {
        return FVM_ERROR;
    }
    try
    {


        FVM_ExecutionWorkScope work(c);
        FVM_Object *data = 0, *frames = 0;
        FVM_Result status = state(clip, data);
        if (status == FVM_OK && data->owner != c)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (status == FVM_OK)
        {
            status = private_object(data, "frames", frames);
        }
        if (status != FVM_OK)
        {
            return status;
        }
        if (!frames || frames->owner != c || frames->indexed.size() > FVM_MOVIECLIP_MAX_FRAMES)
        {
            return FVM_INVALID_ARGUMENT;
        }
        unsigned long selected = 0;
        double numeric = std::numeric_limits<double>::quiet_NaN();
        if (argument.type == FVM_VALUE_NUMBER)
        {
            numeric = argument.number;
            if (c->swf_loaded && std::floor(numeric) != numeric)
            {
                return FVM_OK;
            }
        }
        else if (argument.type == FVM_VALUE_STRING)
        {
            if (c->swf_loaded && !fvm_string_size(argument))
            {
                /* EN: An empty request cannot select an unlabeled frame in a loaded movie.
                 * RU: Пустой запрос загруженного фильма не выбирает кадр без метки. */
                return FVM_OK;
            }
            status = fvm_movieclip_call_text_number(c, work, argument, numeric);
            if (status != FVM_OK)
            {
                return status;
            }
            if (numeric != numeric)
            {
                for (Slots::iterator i = frames->indexed.begin(); i != frames->indexed.end(); ++i)
                {
                    status = work.step();
                    if (status != FVM_OK)
                    {
                        return status;
                    }
                    if (!i->first || i->first > FVM_MOVIECLIP_MAX_FRAMES || i->second.type != FVM_VALUE_OBJECT ||
                        !i->second.object || i->second.object->owner != c)
                    {
                        return FVM_INVALID_ARGUMENT;
                    }
                    FVM_Value label;
                    status = field(i->second.object, "label", label);
                    if (status != FVM_OK || label.type != FVM_VALUE_STRING)
                    {
                        return FVM_INVALID_ARGUMENT;
                    }
                    int order = 0;
                    status = fvm_string_order(label, argument, order, c->swf_loaded);
                    if (status != FVM_OK)
                    {
                        return status;
                    }
                    /* Duplicate labels choose the lowest stored frame, independent of map order. */
                    if (!order && (!selected || i->first < selected))
                    {
                        selected = i->first;
                    }
                }
            }
        }
        else
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (numeric == numeric && numeric != std::numeric_limits<double>::infinity() &&
            numeric != -std::numeric_limits<double>::infinity())
        {
            numeric = numeric < 0 ? std::ceil(numeric) : std::floor(numeric);
            numeric = std::fmod(numeric, 4294967296.0);
            selected = (unsigned long)(numeric < 0 ? numeric + 4294967296.0 : numeric);
        }
        if (!selected || selected > FVM_MOVIECLIP_MAX_FRAMES)
        {
            return FVM_OK;
        }
        Slots::iterator entry = frames->indexed.find(selected);
        if (entry == frames->indexed.end())
        {
            return FVM_OK;
        }
        if (entry->second.type != FVM_VALUE_OBJECT || !entry->second.object)
        {
            return FVM_INVALID_ARGUMENT;
        }


        /* [GC:] Snapshot guard also bounds recursion and restores the caller's debug cursor. */
        struct FrameScope
        {
            FVM_Context *context;                 /* Context owning the root chain and debug cursor. */
            FVM_GCRootFrame frame;                /* [GC:] Temporary block/receiver roots. */
            fvm_detail::vector<FVM_Value> blocks; /* [GC:] Action strings copied before script entry. */
            fvm_detail::string function;          /* Caller debug function name restored on exit. */
            unsigned long offset;                 /* Caller bytecode offset restored on exit. */


            /* [GC:] Link empty block roots before preparing the snapshot. */
            FrameScope(FVM_Context *owner, FVM_Object *receiver)
                : context(owner), function(owner->debug_function), offset(owner->debug_offset)
            {
                owner->debug_function = "[Frame Call]";
                frame.previous = owner->gc_frames;
                frame.stack = &blocks;
                frame.locals = 0;
                frame.receiver = receiver;
                owner->gc_frames = &frame;
                ++owner->script_depth;
            }


            /* [GC:] Unlink the frame and restore nesting/debug state on every exit. */
            ~FrameScope()
            {
                --context->script_depth;
                context->gc_frames = frame.previous;
                context->debug_function.swap(function);
                context->debug_offset = offset;
            }

          private:

            /* Keep root-chain ownership unique. */
            FrameScope(const FrameScope &);
            /* Keep root-chain ownership unique. */
            FrameScope &operator=(const FrameScope &);
        } scope(c, clip);

        bool segmented = false;
        status = snapshot_frame_blocks(c, entry->second.object, scope.blocks, segmented, work);
        if (status != FVM_OK)
        {
            return status;
        }
        for (size_t i = 0; i < scope.blocks.size(); ++i)
        {
            status = work.step();
            if (status != FVM_OK)
            {
                return status;
            }
            status = execute_frame_block(c, clip, scope.blocks[i]);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
    catch (...)
    {
        return FVM_ERROR;
    }
}
