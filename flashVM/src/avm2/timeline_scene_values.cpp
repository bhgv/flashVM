/* Copyright (c) 2026 bhgv
 * [GC:] EN: Create typed, readonly Scene and FrameLabel snapshots.
 * RU: Создавать типизированные снимки Scene и FrameLabel только для чтения.
 */
#include "timeline_scenes.hpp"
#include "loader_state.hpp"
#include "../core/object_root_scope.hpp"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;

enum SnapshotSlot
{
    SnapshotName,   /* Owned scene or frame label name. */
    SnapshotFrames, /* Scene length or the frame label's relative position. */
    SnapshotLabels  /* Array snapshot held by a Scene. */
};


/* [GC:] EN: Allocate one typed snapshot and own its input values before returning it.
 * RU: Создать типизированный снимок и сохранить входные значения до возврата. */
FVM_Result snapshot(FVM_Context *context, int kind, const FVM_Value &name, const FVM_Value &frames,
                    FVM_Object *labels, FVM_Value &out)
{
    FVM_ObjectRootScope root_labels(context, labels);
    FVM_Object *record = 0;
    FVM_Result result = fvm_object_create(context, &record);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, record);
    FVM_Value text = name;
    result = fvm_native_result(context, FVM_OK, &text);
    if (result != FVM_OK)
    {
        return result;
    }
    record->resource_kind = kind;
    record->indexed[SnapshotName] = text;
    record->indexed[SnapshotFrames] = frames;
    if (labels)
    {
        record->indexed[SnapshotLabels] = object(labels);
    }
    out = object(record);
    return FVM_OK;
}
}


/* [GC:] EN/RU: See timeline_scenes.hpp. / См. timeline_scenes.hpp. */
FVM_Result make_scene(FVM_Context *context, const FVM_Value &name, unsigned long frames, FVM_Object *labels,
                      FVM_Value &out)
{
    return snapshot(context, FVM_RESOURCE_AVM2_SCENE, name, number(frames), labels, out);
}


/* [GC:] EN/RU: See timeline_scenes.hpp. / См. timeline_scenes.hpp. */
FVM_Result make_frame_label(FVM_Context *context, const FVM_Value &name, const FVM_Value &frame, FVM_Value &out)
{
    return snapshot(context, FVM_RESOURCE_AVM2_FRAME_LABEL, name, frame, 0, out);
}


/* EN/RU: See timeline_scenes.hpp. / См. timeline_scenes.hpp. */
FVM_Result read_scene_object(FVM_Context *context, const FVM_Value &value, const FVM_Value &name, FVM_Value &out)
{
    if (value.type != FVM_VALUE_OBJECT || !value.object || value.object->owner != context)
    {
        return FVM_NOT_FOUND;
    }
    const int kind = value.object->resource_kind;
    if (kind != FVM_RESOURCE_AVM2_SCENE && kind != FVM_RESOURCE_AVM2_FRAME_LABEL)
    {
        return FVM_NOT_FOUND;
    }
    if (load_name(name, "name"))
    {
        out = load_slot(value.object, SnapshotName);
    }
    else if (load_name(name, kind == FVM_RESOURCE_AVM2_SCENE ? "numFrames" : "frame"))
    {
        out = load_slot(value.object, SnapshotFrames);
    }
    else if (kind == FVM_RESOURCE_AVM2_SCENE && load_name(name, "labels"))
    {
        out = load_slot(value.object, SnapshotLabels);
    }
    else
    {
        return FVM_NOT_FOUND;
    }
    return FVM_OK;
}
}
