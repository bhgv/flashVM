/* Copyright (c) 2026 bhgv
 * [GC:] EN: Manage AS3 frame callbacks and reuse native MovieClip navigation.
 * RU: Управлять кадровыми обработчиками AS3 и использовать нативную навигацию MovieClip.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "bound_method.hpp"
#include "graphics.hpp"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "timeline.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_scene.hpp"
#include "../standard/movieclip_state.hpp"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;
const char TimelineKey[] = "avm2_timeline"; /* Optional private managed frame-script/listener record. */
const unsigned long ScriptSlot = InfoBytes + 1; /* Separate from the shared listener table and sequence slots. */


/* EN: Recognize the three shared listener operations.
 * RU: Распознать три общие операции со слушателями. */
size_t listener_arity(const FVM_Value &name)
{
    if (load_name(name, "addEventListener"))
    {
        return 5;
    }
    if (load_name(name, "removeEventListener"))
    {
        return 3;
    }
    return load_name(name, "hasEventListener") ? 1 : FVM_AVM2_NO_METHOD;
}


/* EN: Identify a frame control and its number of formal parameters.
 * RU: Сопоставить команду таймлайна и число формальных параметров. */
size_t control(const FVM_Value &name, FVM_ExecutionFrame &command, bool &play)
{
    play = load_name(name, "gotoAndPlay");
    if (play || load_name(name, "gotoAndStop"))
    {
        command = FVM_EXEC_GOTO_FRAME;
        return 2;
    }
    if (load_name(name, "play"))
    {
        command = FVM_EXEC_PLAY;
    }
    else if (load_name(name, "stop"))
    {
        command = FVM_EXEC_STOP;
    }
    else if (load_name(name, "nextFrame"))
    {
        command = FVM_EXEC_NEXT_FRAME;
    }
    else if (load_name(name, "prevFrame"))
    {
        command = FVM_EXEC_PREVIOUS_FRAME;
    }
    else
    {
        return FVM_AVM2_NO_METHOD;
    }
    return 0;
}


/* [GC:] EN: Borrow optional metadata without allocating in each display tick.
 * RU: Заимствовать метаданные без выделения памяти при каждом тике. */
FVM_Object *metadata(FVM_Object &data)
{
    for (Properties::const_iterator i = data.properties.begin(); i != data.properties.end(); ++i)
    {
        if (i->first.size() == sizeof(TimelineKey) - 1 &&
            std::memcmp(i->first.data(), TimelineKey, sizeof(TimelineKey) - 1) == 0 &&
            i->second.type == FVM_VALUE_OBJECT)
        {
            return i->second.object;
        }
    }
    return 0;
}


/* [GC:] EN: Create rooted listener and script tables before attaching them to data.
 * RU: Создать удерживаемые таблицы слушателей и скриптов до присоединения к data. */
FVM_Result ensure_metadata(FVM_Object &data, FVM_Object *&record)
{
    record = metadata(data);
    if (record)
    {
        return FVM_OK;
    }
    FVM_Context *context = data.owner;
    FVM_Result status = fvm_object_create(context, &record);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(context, record);
    FVM_Object *table = 0;
    status = fvm_object_create(context, &table);
    if (status == FVM_OK)
    {
        record->indexed[InfoListeners] = object(table);
        record->indexed[InfoSequence] = number(0);
        status = fvm_object_create(context, &table);
    }
    if (status == FVM_OK)
    {
        record->indexed[ScriptSlot] = object(table);
        data.properties[TimelineKey] = object(record);
    }
    return status;
}


/* EN: Report an invalid timeline address as an AS3 ArgumentError.
 * RU: Сообщить о неверном адресе кадра через ArgumentError AS3. */
FVM_Result bad_frame(FVM_Context *context)
{
    return raise_error(context, NativeArgumentError, "Frame or scene not found", FVM_AVM2_FRAME_NOT_FOUND);
}
}


/* EN/RU: See timeline.hpp. / См. timeline.hpp. */
size_t timeline_arity(const FVM_Value &name, bool movieclip)
{
    const size_t listeners = listener_arity(name);
    if (listeners != FVM_AVM2_NO_METHOD || !movieclip)
    {
        return listeners;
    }
    if (load_name(name, "addFrameScript"))
    {
        return 0;
    }
    FVM_ExecutionFrame command;
    bool play;
    return control(name, command, play);
}


/* EN/RU: See timeline.hpp. / См. timeline.hpp. */
FVM_Result read_frame_label(FVM_Object &clip, FVM_Value &out)
{
    FVM_Object *data = 0, *frames = 0;
    unsigned long frame = 0;
    FVM_Result status = state(&clip, data);
    if (status == FVM_OK)
    {
        status = private_object(data, "frames", frames);
    }
    if (status == FVM_OK)
    {
        status = integer_field(data, "frame", FVM_MOVIECLIP_MAX_FRAMES, frame);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    out = object(0);
    unsigned long latest = 0;
    for (Slots::const_iterator i = frames->indexed.begin(); i != frames->indexed.end(); ++i)
    {
        if (i->first > latest && i->first <= frame && i->second.type == FVM_VALUE_OBJECT)
        {
            FVM_Value label;
            if (field(i->second.object, "label", label) == FVM_OK && label.type == FVM_VALUE_STRING &&
                fvm_value_string_size(&label))
            {
                latest = i->first;
                out = label;
            }
        }
    }
    return FVM_OK;
}


/* EN/RU: See timeline.hpp. / См. timeline.hpp. */
FVM_Result TimelineOperation::register_scripts(FVM_Object &clip, size_t count, const FVM_Value *args)
{
    FVM_Context *context = clip.owner;
    if (count % 2)
    {
        return raise_error(context, NativeArgumentError, "Frame scripts need index and Function pairs",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (!count)
    {
        return FVM_OK;
    }
    FVM_Object *data = 0;
    unsigned long total = 0;
    FVM_Result status = state(&clip, data);
    if (status == FVM_OK)
    {
        status = integer_field(data, "total", FVM_MOVIECLIP_MAX_FRAMES, total);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope data_root(context, data);
    fvm_detail::vector<FVM_Value> values(count);
    FVM_ValueVectorRootScope roots(context, values);
    for (size_t i = 0; i < count; i += 2)
    {
        values[i] = args[i];
        values[i + 1] = args[i + 1];
        status = frame_.coerce_operand(values[i], UIntType, FVM_AVM2_NO_CLASS);
        if (status == FVM_OK)
        {
            status = frame_.coerce_operand(values[i + 1], FunctionType, FVM_AVM2_NO_CLASS);
        }
        if (status != FVM_OK)
        {
            return status;
        }
        if (values[i].number >= total)
        {
            return bad_frame(context);
        }
    }
    FVM_Object *record = 0;
    status = ensure_metadata(*data, record);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_Object *table = load_object(record, ScriptSlot);
    Slots next = table->indexed;
    for (size_t i = 0; i < count; i += 2)
    {
        const unsigned long slot = static_cast<unsigned long>(values[i].number) + 1;
        if (values[i + 1].type == FVM_VALUE_NULL)
        {
            next.erase(slot);
        }
        else
        {
            next[slot] = values[i + 1];
        }
    }
    table->indexed.swap(next);
    return FVM_OK;
}


/* EN/RU: See timeline.hpp. / См. timeline.hpp. */
FVM_Result TimelineOperation::call(FVM_Object &clip, const FVM_Value &name, size_t count,
                                    const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = clip.owner;
    FVM_Object *data = 0;
    if (state(&clip, data) != FVM_OK)
    {
        return FVM_NOT_FOUND;
    }
    FVM_ObjectRootScope data_root(context, data);
    const size_t listeners = listener_arity(name);
    fvm_value_undefined(&out);
    if (listeners != FVM_AVM2_NO_METHOD)
    {
        const size_t required = listeners == 1 ? 1 : 2;
        if (count < required || count > listeners)
        {
            return raise_error(context, NativeArgumentError, "Wrong number of listener arguments",
                FVM_AVM2_ARGUMENT_COUNT_ERROR);
        }
        if (!load_name(args[0], "enterFrame"))
        {
            return FVM_UNSUPPORTED;
        }
        FVM_Object *record = metadata(*data);
        if (!record && !load_name(name, "addEventListener"))
        {
            if (listeners == 1)
            {
                fvm_value_boolean(&out, false);
            }
            return FVM_OK;
        }
        const FVM_Result status = ensure_metadata(*data, record);
        return status == FVM_OK ? loader_listeners(record, name, count, args, out) : status;
    }
    if (!display_matches(&clip, MovieClipType))
    {
        return FVM_NOT_FOUND;
    }
    if (load_name(name, "addFrameScript"))
    {
        return register_scripts(clip, count, args);
    }
    FVM_ExecutionFrame command;
    bool play;
    const size_t arity = control(name, command, play);
    if (arity == FVM_AVM2_NO_METHOD)
    {
        return FVM_NOT_FOUND;
    }
    if (count > arity || (arity && !count))
    {
        return raise_error(context, NativeArgumentError, "Wrong number of timeline arguments",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (!arity)
    {
        return fvm_movieclip_frame_control(context, &clip, command, 0, 0);
    }
    if (count > 1 && args[1].type != FVM_VALUE_NULL && args[1].type != FVM_VALUE_UNDEFINED)
    {
        return bad_frame(context);
    }
    FVM_Value address = args[0];
    if (address.type != FVM_VALUE_STRING)
    {
        const FVM_Result converted = frame_.coerce_operand(address, IntType, FVM_AVM2_NO_CLASS);
        if (converted != FVM_OK)
        {
            return converted;
        }
        unsigned long total = 0;
        const FVM_Result status = integer_field(data, "total", FVM_MOVIECLIP_MAX_FRAMES, total);
        if (status != FVM_OK || !(address.number >= 1 && address.number <= total))
        {
            return status != FVM_OK ? status : bad_frame(context);
        }
    }
    const FVM_Result status = fvm_movieclip_frame_control(context, &clip, command, &address, play);
    return status == FVM_NOT_FOUND ? bad_frame(context) : status;
}


/* [GC:] EN/RU: See timeline.hpp. / См. timeline.hpp. */
FVM_Result dispatch_timeline(FVM_Object &clip, FVM_Object &data, unsigned long frame, bool entered,
                             FVM_ExecutionWorkScope &work, FVM_NativeCallGuard &guard)
{
    FVM_Object *record = metadata(data);
    if (!record)
    {
        return FVM_OK;
    }
    FVM_ObjectRootScope clip_root(clip.owner, &clip);
    FVM_ObjectRootScope retained(clip.owner, record);
    FVM_NativeCallGuard::RootedRegion rooted(guard);
    FVM_Result status = dispatch_enter_frame(record, &clip, work);
    if (status != FVM_OK || !entered)
    {
        return status;
    }
    FVM_Object *callback = load_object(load_object(record, ScriptSlot), frame);
    if (!callback)
    {
        return FVM_OK;
    }
    bool removed = false;
    status = fvm_movieclip_scene_removed(clip.owner, &clip, &removed);
    if (status != FVM_OK || removed)
    {
        return status;
    }
    FVM_ObjectRootScope keep_callback(clip.owner, callback);
    status = work.step();
    return status == FVM_OK ? deliver_function(callback, 0, 0, work) : status;
}
}
