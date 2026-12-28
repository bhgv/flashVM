/* Copyright (c) 2026 bhgv
 * [GC:] EN: Manage AS3 frame callbacks and reuse native MovieClip navigation.
 * RU: Управлять кадровыми обработчиками AS3 и использовать нативную навигацию MovieClip.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "bound_method.hpp"
#include "builtin_version.hpp"
#include "domain_resource.hpp"
#include "movie_security.hpp"
#include "stage.hpp"
#include "events.hpp"
#include "frame_phases.hpp"
#include "graphics.hpp"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "timeline.hpp"
#include "timeline_scenes.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_scene.hpp"
#include "../standard/movieclip_state.hpp"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;
const fvm_detail::string FrameScripts("avm2_frame_scripts"); /* Private frame-to-callback table. */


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


/* [GC:] EN: Borrow optional frame scripts without allocating in each display tick.
 * RU: Заимствовать кадровые скрипты без выделения памяти при каждом тике. */
FVM_Object *frame_scripts(FVM_Object &data)
{
    const Properties::const_iterator i = data.properties.find(FrameScripts);
    return i == data.properties.end() ? 0 : i->second.object;
}


/* [GC:] EN: Create the callback table when the first registration is installed.
 * RU: Создать таблицу кадровых вызовов при первой регистрации. */
FVM_Result ensure_frame_scripts(FVM_Object &data, FVM_Object *&table)
{
    table = frame_scripts(data);
    if (table)
    {
        return FVM_OK;
    }
    const FVM_Result status = fvm_object_create(data.owner, &table);
    if (status == FVM_OK)
    {
        data.properties[FrameScripts] = object(table);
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
    if (!movieclip)
    {
        return FVM_AVM2_NO_METHOD;
    }
    if (load_name(name, "addFrameScript") || load_name(name, "nextScene") || load_name(name, "prevScene"))
    {
        return 0;
    }
    FVM_ExecutionFrame command;
    bool play;
    return control(name, command, play);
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
    FVM_Object *table = 0;
    status = ensure_frame_scripts(*data, table);
    if (status != FVM_OK)
    {
        return status;
    }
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
    for (size_t i = 0; i < count; i += 2)
    {
        if (values[i + 1].type != FVM_VALUE_NULL)
        {
            FramePhases::record_late_script(*context, clip, *data, static_cast<unsigned long>(values[i].number) + 1);
        }
    }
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
    fvm_value_undefined(&out);
    if (!display_matches(&clip, MovieClipType))
    {
        return FVM_NOT_FOUND;
    }
    if (load_name(name, "addFrameScript"))
    {
        return register_scripts(clip, count, args);
    }
    const FramePhases::SeekCaller caller(*context, frame_.available_, frame_.depth_ + 1);
    const bool next_scene = load_name(name, "nextScene");
    if (next_scene || load_name(name, "prevScene"))
    {
        if (count)
        {
            return raise_error(context, NativeArgumentError, "Wrong number of scene arguments",
                FVM_AVM2_ARGUMENT_COUNT_ERROR);
        }
        unsigned long frame = 0;
        const FVM_Result status = adjacent_scene_frame(clip, *data, next_scene, frame);
        const FVM_Value address = number(frame);
        return status == FVM_OK && frame ?
            fvm_movieclip_frame_control(context, &clip, FVM_EXEC_GOTO_FRAME, &address, true) : status;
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
        const unsigned long selected = FramePhases::visible_frame(clip, *data);
        if (selected && (command == FVM_EXEC_NEXT_FRAME || command == FVM_EXEC_PREVIOUS_FRAME))
        {
            const FVM_Value address = number(command == FVM_EXEC_NEXT_FRAME ? selected + 1 : selected - 1);
            return fvm_movieclip_frame_control(context, &clip, FVM_EXEC_GOTO_FRAME, &address, false);
        }
        return fvm_movieclip_frame_control(context, &clip, command, 0, 0);
    }
    fvm_detail::vector<FVM_Value> values(2);
    FVM_ValueVectorRootScope roots(context, values);
    FVM_Value &address = values[0], &scene = values[1];
    address = args[0];
    scene = count > 1 ? args[1] : object(0);
    if (address.type != FVM_VALUE_STRING)
    {
        const FVM_Result converted = frame_.coerce_operand(address, IntType, FVM_AVM2_NO_CLASS);
        if (converted != FVM_OK)
        {
            return converted;
        }
    }
    const FVM_Result converted = frame_.coerce_operand(scene, StringType, FVM_AVM2_NO_CLASS);
    if (converted != FVM_OK)
    {
        return converted;
    }
    FVM_Value absolute;
    const FVM_Result status = resolve_scene_frame(clip, *data, address, scene, frame_.script_.work, absolute);
    if (status != FVM_OK)
    {
        return status == FVM_NOT_FOUND ? bad_frame(context) : status;
    }
    if (FramePhases::dispatching_constructed(*context))
    {
        FVM_Value current, entered;
        if (field(data, "frame", current) == FVM_OK && current.type == FVM_VALUE_NUMBER &&
            current.number == absolute.number && field(data, "entered", entered) == FVM_OK &&
            entered.type == FVM_VALUE_NUMBER && entered.number)
        {
            const FVM_Result result = fvm_movieclip_frame_control(context, &clip, play ? FVM_EXEC_PLAY : FVM_EXEC_STOP, 0, 0);
            if (result == FVM_OK)
            {
                FramePhases::hold_constructed_seek(*context, clip, *data);
            }
            return result;
        }
    }
    return fvm_movieclip_frame_control(context, &clip, command, &absolute, play);
}


/* [GC:] EN/RU: See timeline.hpp. / См. timeline.hpp. */
FVM_Result TimelineOperation::stop_all(FVM_Object &clip, size_t count, FVM_Value &out)
{
    FVM_Context *context = clip.owner;
    const FVM_AVM2Movie &declaring = frame_.script_.movie;
    FVM_Object *active = context->avm2_calling_movie;
    const FVM_AVM2Movie *caller = fvm_avm2_domain_plan(active);
    if (native_api_level(declaring.swf_version, declaring.api_profile) < FVM_AVM2_API_FP11_8 ||
        (caller && native_api_level(caller->swf_version, caller->api_profile) < FVM_AVM2_API_FP11_8) ||
        !display_matches(&clip, DisplayContainerType))
    {
        return FVM_NOT_FOUND;
    }
    if (count)
    {
        return raise_error(context, NativeArgumentError, "stopAllMovieClips takes no arguments",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_value_undefined(&out);
    if (clip.resource_kind == FVM_RESOURCE_AVM2_STAGE && !stage_document(clip))
    {
        return FVM_NOT_FOUND;
    }

    /* [GC:] No script or host callbacks are entered while borrowing scene edges.
     * Preflight the entire accessible subtree on the existing work budget so
     * an exhausted traversal cannot change some timelines before failing.
     * Нет вызовов сценария/хоста при заимствовании рёбер сцены.
     * Полный обход доступного поддерева на общем бюджете до остановки. */
    FVM_NativeCallGuard barrier(context);
    FVM_ObjectRootScope root(context, &clip);
    /* [GC:] A host-delivered bound callback has no active script. Use its
     * declaring movie, never the trusted host as a sandbox bypass.
     * У callback от хоста без активного скрипта используем его фильм
     * объявления, а не неограниченные полномочия хоста. */
    MovieSecurityScope security(*context, active ? active : declaring.resource);
    FVM_ExecutionWorkScope &work = frame_.script_.work;
    fvm_detail::vector<FVM_Object *> pending, targets;
    pending.push_back(&clip);
    while (!pending.empty())
    {
        FVM_Object *node = pending.back();
        pending.pop_back();
        bool allowed = false;
        FVM_Result result = work.step();
        if (result == FVM_OK)
        {
            result = query_display_script(context, node, allowed);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        if (!allowed)
        {
            continue;
        }
        if (display_matches(node, MovieClipType))
        {
            targets.push_back(node);
        }
        if (!display_matches(node, DisplayContainerType))
        {
            continue;
        }
        FVM_Object *children = 0;
        result = fvm_movieclip_scene_children(node, &children);
        if (result != FVM_OK)
        {
            return result;
        }
        for (Slots::const_iterator child = children->indexed.begin(); child != children->indexed.end(); ++child)
        {
            result = work.step();
            if (result != FVM_OK)
            {
                return result;
            }
            if (child->second.type != FVM_VALUE_OBJECT || !child->second.object ||
                child->second.object->owner != context)
            {
                return FVM_INVALID_ARGUMENT;
            }
            pending.push_back(child->second.object);
        }
    }
    for (size_t i = 0; i < targets.size(); ++i)
    {
        const FVM_Result result = fvm_movieclip_frame_control(context, targets[i], FVM_EXEC_STOP, 0, 0);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See timeline.hpp. / См. timeline.hpp. */
FVM_Result dispatch_frame_script(FVM_Object &clip, FVM_Object &data, unsigned long frame,
                                 bool departing, FVM_ExecutionWorkScope &work)
{
    FVM_Object *table = frame_scripts(data);
    FVM_Object *callback = table ? load_object(table, frame) : 0;
    if (!callback)
    {
        return FVM_OK;
    }
    bool removed = false;
    FVM_Result status = fvm_movieclip_scene_removed(clip.owner, &clip, &removed);
    if (status != FVM_OK || (removed && !departing))
    {
        return status;
    }
    FVM_ObjectRootScope keep_callback(clip.owner, callback);
    status = work.step();
    return status == FVM_OK ? deliver_function(callback, 0, 0, work) : status;
}
}
