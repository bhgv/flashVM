/* Copyright (c) 2026 bhgv
 * [GC:] EN: Read scene ranges and label snapshots from the native timeline.
 * RU: Читать диапазоны сцен и снимки меток из нативной шкалы.
 */
#include "timeline_scenes.hpp"
#include "caller_api_level.hpp"
#include "host_bindings.hpp"
#include "flashvm/movieclip.h"
#include "frame_phases.hpp"
#include "loader_state.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/base_state.hpp"
#include "../swf/scene_labels.hpp"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;

/* EN: Borrow the name and positions of one scene, or an entire unnamed timeline.
 * RU: Заимствовать имя и позиции сцены или всей шкалы без имени. */
struct Scene
{
    FVM_Value name;      /* Counted name retained by the frames table. */
    unsigned long first; /* Absolute, one-based first frame. */
    unsigned long end;   /* Exclusive absolute end. */
};


/* EN: Read one indexed record from the ordered native metadata.
 * RU: Прочитать запись с индексом из упорядоченных нативных метаданных. */
FVM_Object *entry(const FVM_Object *table, unsigned long index)
{
    return load_object(table, index);
}


/* EN: Read the absolute frame stored in an ordered metadata entry.
 * RU: Прочитать абсолютный кадр из упорядоченной записи метаданных. */
unsigned long position(const FVM_Object *table, unsigned long index)
{
    return static_cast<unsigned long>(load_slot(entry(table, index), FVM_SWF_NAMED_FRAME_SLOT).number);
}


/* EN: Find the first record at or after frame in the ordered table.
 * RU: Найти первую запись на frame или позднее в упорядоченной таблице. */
unsigned long first_entry(const FVM_Object *table, unsigned long frame)
{
    unsigned long left = 0, right = table ? table->indexed.size() : 0;
    while (left < right)
    {
        const unsigned long middle = left + (right - left) / 2;
        if (position(table, middle) < frame)
        {
            left = middle + 1;
        }
        else
        {
            right = middle;
        }
    }
    return left;
}


/* EN: Match counted names exactly, preserving case and embedded bytes.
 * RU: Точно сравнить имена по длине и байтам с учётом регистра. */
bool same_name(const FVM_Value &a, const FVM_Value &b)
{
    return a.type == FVM_VALUE_STRING && b.type == FVM_VALUE_STRING &&
        fvm_value_string_size(&a) == fvm_value_string_size(&b) &&
        !std::memcmp(a.string, b.string, fvm_value_string_size(&a));
}


/* EN: Borrow a clip's frame data and present a single view of both SWF label sources.
 * RU: Заимствовать данные кадров и представить оба источника меток SWF. */
struct Timeline
{
    FVM_Object *frames;       /* Private editable frame table. */
    FVM_Object *scenes;       /* Ordered scene metadata, if present. */
    FVM_Object *labels;       /* Ordered frame label metadata, if present. */
    unsigned long total;     /* Number of frames in the full timeline. */
    unsigned long current;   /* Absolute selected frame. */
    unsigned long scene_gap; /* One implicit scene before the first authored offset, if needed. */


    /* EN: Borrow checked state without allocating script values.
     * RU: Заимствовать проверенное состояние без создания значений скрипта. */
    FVM_Result read(FVM_Object &clip, FVM_Object &data)
    {
        FVM_Result result = private_object(&data, "frames", frames);
        if (result == FVM_OK)
        {
            current = FramePhases::visible_frame(clip, data);
            if (!current)
            {
                result = integer_field(&data, "frame", FVM_MOVIECLIP_MAX_FRAMES, current);
            }
        }
        if (result == FVM_OK)
        {
            result = integer_field(&data, "total", FVM_MOVIECLIP_MAX_FRAMES, total);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        if (!current || current > total)
        {
            return FVM_INVALID_ARGUMENT;
        }
        scenes = labels = 0;
        private_object(frames, FVM_SWF_SCENE_TABLE, scenes);
        private_object(frames, FVM_SWF_LABEL_TABLE, labels);
        scene_gap = !scenes || position(scenes, 0) > 1 ? 1 : 0;
        return FVM_OK;
    }


    /* EN: Count authored scenes plus the implicit leading range.
     * RU: Посчитать авторские сцены и неявный начальный диапазон. */
    unsigned long scene_count() const
    {
        return (scenes ? scenes->indexed.size() : 0) + scene_gap;
    }


    /* EN: Locate the scene containing the current absolute frame.
     * RU: Найти сцену, содержащую текущий абсолютный кадр. */
    unsigned long scene_index() const
    {
        const unsigned long after = first_entry(scenes, current + 1) + scene_gap;
        return after ? after - 1 : 0;
    }


    /* EN: Read the bounds and name of one valid ordinal.
     * RU: Прочитать границы и имя сцены с допустимым индексом. */
    Scene scene(unsigned long index) const
    {
        Scene out;
        if (index < scene_gap)
        {
            out.first = 1;
            fvm_value_string(&out.name, "");
        }
        else
        {
            out.first = position(scenes, index - scene_gap);
            out.name = load_slot(entry(scenes, index - scene_gap), FVM_SWF_FRAME_NAME_SLOT);
        }
        out.end = index + 1 == scene_count() ? total + 1 : position(scenes, index + 1 - scene_gap);
        return out;
    }


    /* EN: Read a FrameLabel tag or a programmatically assigned native label.
     * RU: Прочитать метку тега FrameLabel или метку, заданную нативным кодом. */
    FVM_Value native_label(unsigned long frame) const
    {
        FVM_Value value;
        FVM_Object *record = load_object(frames, frame);
        if (record && field(record, "label", value) == FVM_OK && value.type == FVM_VALUE_STRING &&
            fvm_value_string_size(&value))
        {
            return value;
        }
        return object(0);
    }
};


/* [GC:] EN: Append a newly typed relative frame label to a rooted output array.
 * RU: Дописать новую типизированную относительную метку в удерживаемый массив. */
FVM_Result append_label(FVM_Object &array, unsigned long &length, const FVM_Value &name, unsigned long frame)
{
    FVM_Value value;
    FVM_Result result = make_frame_label(array.owner, name, number(frame), value);
    if (result == FVM_OK)
    {
        result = fvm_array_store_own(array.owner, &array, length++, value);
    }
    return result;
}


/* [GC:] EN: Merge both kinds of labels in frame order, suppressing copies of the same native label.
 * RU: Объединить оба источника меток по порядку кадров, исключая повтор нативной метки. */
FVM_Result label_array(const Timeline &timeline, const Scene &scene, FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    FVM_Context *context = timeline.frames->owner;
    FVM_Object *array = 0;
    FVM_Result result = fvm_array_create_like(context, 0, 0, &array, true);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, array);
    unsigned long length = 0;
    unsigned long next = first_entry(timeline.labels, scene.first);
    const unsigned long end = first_entry(timeline.labels, scene.end);
    for (unsigned long frame = scene.first; frame < scene.end; ++frame)
    {
        result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        const unsigned long relative = frame - scene.first + 1;
        FVM_Value native = timeline.native_label(frame);
        while (next < end && position(timeline.labels, next) == frame)
        {
            const FVM_Value name = load_slot(entry(timeline.labels, next++), FVM_SWF_FRAME_NAME_SLOT);
            if (same_name(name, native))
            {
                native = object(0);
            }
            result = work.step();
            if (result == FVM_OK)
            {
                result = append_label(*array, length, name, relative);
            }
            if (result != FVM_OK)
            {
                return result;
            }
        }
        if (native.type == FVM_VALUE_STRING)
        {
            result = append_label(*array, length, native, relative);
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    fvm_value_number(&array->resource_result, length);
    out = object(array);
    return FVM_OK;
}


/* [GC:] EN: Make one readonly Scene snapshot holding a fresh Array of relative labels.
 * RU: Создать снимок Scene только для чтения с новым массивом относительных меток. */
FVM_Result scene_value(const Timeline &timeline, const Scene &scene, FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    FVM_Value labels;
    const FVM_Result result = label_array(timeline, scene, work, labels);
    return result == FVM_OK ?
        make_scene(timeline.frames->owner, scene.name, scene.end - scene.first, labels.object, out) : result;
}


/* EN: Read the last label in the whole movie, or only a label on the current frame.
 * RU: Прочитать последнюю метку фильма или метку только на текущем кадре. */
FVM_Result current_label(const Timeline &timeline, bool exact, FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    const unsigned long after = first_entry(timeline.labels, timeline.current + 1);
    const unsigned long first = after ? position(timeline.labels, after - 1) : 0;
    const unsigned long limit = exact && first != timeline.current ? timeline.current - 1 : first;
    out = object(0);
    for (unsigned long frame = timeline.current; frame > limit; --frame)
    {
        const FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        out = timeline.native_label(frame);
        if (out.type == FVM_VALUE_STRING)
        {
            return FVM_OK;
        }
    }
    if (first && (!exact || first == timeline.current))
    {
        out = load_slot(entry(timeline.labels, after - 1), FVM_SWF_FRAME_NAME_SLOT);
    }
    return FVM_OK;
}
}


/* EN/RU: See timeline_scenes.hpp. / См. timeline_scenes.hpp. */
bool has_timeline_property(const FVM_Value &name)
{
    return load_name(name, "currentFrame") || load_name(name, "framesLoaded") || load_name(name, "currentLabel") ||
        load_name(name, "currentFrameLabel") || load_name(name, "scenes") || load_name(name, "currentScene") ||
        load_name(name, "currentLabels");
}


/* EN/RU: See timeline_scenes.hpp. / См. timeline_scenes.hpp. */
bool movieclip_playing_property(FVM_Object *clip, const FVM_Value &name, unsigned int version)
{
    return clip && load_name(name, "isPlaying") && display_matches(clip, MovieClipType) &&
        caller_fp11(clip->owner, version);
}


/* [GC:] EN/RU: See timeline_scenes.hpp. / См. timeline_scenes.hpp. */
FVM_Result read_timeline_property(FVM_Object &clip, const FVM_Value &name, FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    if (load_name(name, "isPlaying"))
    {
        FVM_MovieClipPlaybackInfo playback;
        playback.struct_size = sizeof(playback);
        const FVM_Result result = fvm_movieclip_get_playback_info(clip.owner, &clip, &playback);
        if (result == FVM_OK)
        {
            fvm_value_boolean(&out, playback.playing);
        }
        return result;
    }
    FVM_Object *data = 0;
    Timeline timeline;
    FVM_Result result = state(&clip, data);
    if (result == FVM_OK)
    {
        result = timeline.read(clip, *data);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    if (load_name(name, "currentLabel") || load_name(name, "currentFrameLabel"))
    {
        return current_label(timeline, load_name(name, "currentFrameLabel"), work, out);
    }
    if (load_name(name, "framesLoaded"))
    {
        out = number(timeline.total);
        return FVM_OK;
    }
    const Scene scene = timeline.scene(timeline.scene_index());
    if (load_name(name, "currentFrame"))
    {
        out = number(timeline.current - scene.first + 1);
        return FVM_OK;
    }
    if (load_name(name, "currentLabels"))
    {
        return label_array(timeline, scene, work, out);
    }
    if (load_name(name, "currentScene"))
    {
        return scene_value(timeline, scene, work, out);
    }
    FVM_Object *array = 0;
    const unsigned long length = timeline.scene_count();
    result = fvm_array_create_like(clip.owner, 0, length, &array, true);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(clip.owner, array);
    for (unsigned long i = 0; i < length; ++i)
    {
        FVM_Value value;
        result = work.step();
        if (result == FVM_OK)
        {
            result = scene_value(timeline, timeline.scene(i), work, value);
        }
        if (result == FVM_OK)
        {
            result = fvm_array_store_own(clip.owner, array, i, value);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    out = object(array);
    return FVM_OK;
}


/* EN/RU: See timeline_scenes.hpp. / См. timeline_scenes.hpp. */
FVM_Result resolve_scene_frame(FVM_Object &clip, FVM_Object &data, const FVM_Value &address, const FVM_Value &name,
                               FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    Timeline timeline;
    FVM_Result result = timeline.read(clip, data);
    if (result != FVM_OK)
    {
        return result;
    }
    const bool named = name.type == FVM_VALUE_STRING;
    unsigned long index = timeline.scene_index();
    if (named)
    {
        for (index = 0; index < timeline.scene_count(); ++index)
        {
            result = work.step();
            if (result != FVM_OK || same_name(timeline.scene(index).name, name))
            {
                break;
            }
        }
        if (result != FVM_OK || index == timeline.scene_count())
        {
            return result == FVM_OK ? FVM_NOT_FOUND : result;
        }
    }
    const Scene scene = timeline.scene(index);
    if (address.type == FVM_VALUE_NUMBER)
    {
        if (!(address.number >= 1 && address.number <= scene.end - scene.first))
        {
            return FVM_NOT_FOUND;
        }
        out = number(scene.first + address.number - 1);
        return FVM_OK;
    }
    const unsigned long start = named ? scene.first : 1;
    const unsigned long end = named ? scene.end : timeline.total + 1;
    unsigned long next = first_entry(timeline.labels, start);
    const unsigned long past = first_entry(timeline.labels, end);
    for (unsigned long frame = start; frame < end; ++frame)
    {
        result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        while (next < past && position(timeline.labels, next) == frame)
        {
            if (same_name(load_slot(entry(timeline.labels, next++), FVM_SWF_FRAME_NAME_SLOT), address))
            {
                out = number(frame);
                return FVM_OK;
            }
            result = work.step();
            if (result != FVM_OK)
            {
                return result;
            }
        }
        if (same_name(timeline.native_label(frame), address))
        {
            out = number(frame);
            return FVM_OK;
        }
    }
    return FVM_NOT_FOUND;
}


/* EN/RU: See timeline_scenes.hpp. / См. timeline_scenes.hpp. */
FVM_Result adjacent_scene_frame(FVM_Object &clip, FVM_Object &data, bool forward, unsigned long &out)
{
    Timeline timeline;
    const FVM_Result result = timeline.read(clip, data);
    if (result != FVM_OK)
    {
        return result;
    }
    out = 0;
    if (timeline.scenes)
    {
        unsigned long index = timeline.scene_index();
        if (forward && index + 1 < timeline.scene_count())
        {
            ++index;
        }
        else if (!forward && index)
        {
            --index;
        }
        out = timeline.scene(index).first;
    }
    return FVM_OK;
}
}
