/* Copyright (c) 2026 bhgv
 * EN: Build managed frame controls and copy action payloads from parsed timelines.
 * RU: Построение управляемых кадров и копирование байткода из разобранных шкал.
 */
#include "timeline.hpp"
#include "../core/runtime.hpp"
#include "../standard/movieclip_sound_constants.h"

namespace fvm_swf
{


/* [GC:] EN/RU: See timeline.hpp. / См. timeline.hpp. */
FVM_Value managed(FVM_Object *object)
{
    FVM_Value value;
    fvm_value_undefined(&value);
    value.type = FVM_VALUE_OBJECT;
    value.object = object;
    return value;
}


/* [GC:] EN: Copy count keyed components into a record owned by c.
 * RU: Скопировать count именованных компонент в запись контекста c. */
static FVM_Result
component_record(FVM_Context *c, const char *const *keys, const double *values, size_t count, FVM_Object **out)
{
    FVM_Object *record = 0;
    FVM_Result r = fvm_object_create(c, &record);
    if (r != FVM_OK)
    {
        return r;
    }
    for (size_t i = 0; i < count; ++i)
    {
        FVM_Value value;
        fvm_value_number(&value, values[i]);
        record->properties[keys[i]] = value;
    }
    *out = record;
    return FVM_OK;
}


/* [GC:] EN: Build a control in c using definitions and copy events from source
 * into owned storage. On success, out points to the record in the context.
 * RU: Построить команду в c по definitions и скопировать действия из source.
 * При успехе out указывает на запись, принадлежащую контексту. */
static FVM_Result build_control(FVM_Context *c, const FVM_SWFPlacement &control, FVM_Object *definitions,
    const fvm_detail::vector<unsigned char> &source, unsigned long debug_image, FVM_Object **out)
{
    FVM_Object *record = 0;
    FVM_Result r = fvm_object_create(c, &record);
    if (r != FVM_OK)
    {
        return r;
    }
    const char *fields[] = {"op", "flags", "depth", "token", "character", "ratio", "background"};
    const unsigned long values[] = {
        control.tag, control.flags, control.depth, control.token, control.character, control.ratio, control.background};
    for (size_t i = 0; i < sizeof(fields) / sizeof(fields[0]); ++i)
    {
        FVM_Value value;
        fvm_value_number(&value, values[i]);
        record->properties[fields[i]] = value;
    }
    if (control.tag == FVM_SWF_TAG_SET_TAB_INDEX)
    {
        FVM_Value value;
        fvm_value_number(&value, control.tab_index);
        record->properties["swf_tab_index"] = value;
    }
    /* [GC:] The symbol edge retains its definition without a process-local dictionary pointer. */
    if (control.flags & 2)
    {
        const fvm_detail::map<unsigned long, FVM_Value>::const_iterator symbol =
            definitions->indexed.find(control.character);
        if (symbol == definitions->indexed.end() || symbol->second.type != FVM_VALUE_OBJECT || !symbol->second.object)
        {
            return FVM_INVALID_ARGUMENT;
        }
        record->properties["symbol"] = symbol->second;
    }
    if (control.flags & 4)
    {
        const char *keys[] = {"xx", "yx", "xy", "yy", "x0", "y0"};
        const double values[] = {control.matrix.xx,
                                 control.matrix.yx,
                                 control.matrix.xy,
                                 control.matrix.yy,
                                 control.matrix.x0,
                                 control.matrix.y0};
        FVM_Object *matrix = 0;
        r = component_record(c, keys, values, 6, &matrix);
        if (r != FVM_OK)
        {
            return r;
        }
        /* [GC:] Retain the immutable affine record with this control. */
        record->properties["matrix"] = managed(matrix);
    }
    if (control.flags & 8)
    {
        const char *keys[] = {"rm", "gm", "bm", "am", "ra", "ga", "ba", "aa"};
        double values[8];
        for (unsigned int i = 0; i < 4; ++i)
        {
            values[i] = control.color.multiply[i];
            values[i + 4] = control.color.add[i];
        }
        FVM_Object *color = 0;
        r = component_record(c, keys, values, 8, &color);
        if (r != FVM_OK)
        {
            return r;
        }
        /* [GC:] Retain color data with the control for later scene application. */
        record->properties["color"] = managed(color);
    }
    if (control.flags & 32)
    {
        FVM_Value name;
        fvm_value_string(&name, control.name.c_str());
        r = fvm_object_set(c, record, "name", &name);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    if (control.flags & FVM_SWF_PLACE_HAS_CLIP_DEPTH)
    {
        FVM_Value value;
        fvm_value_number(&value, control.clip_depth);
        record->properties["clip_depth"] = value;
    }
    if (control.effect_flags & FVM_SWF_PLACE3_BLEND)
    {
        FVM_Value mode;
        fvm_value_number(&mode, control.blend_mode);
        record->properties["swf_blend"] = mode;
    }
    if (control.effect_flags & FVM_SWF_PLACE3_BITMAP_CACHE)
    {
        FVM_Value cache;
        fvm_value_number(&cache, control.cache_bitmap);
        record->properties["swf_cache"] = cache;
    }
    if (control.effect_flags & FVM_SWF_PLACE3_FILTERS)
    {
        FVM_Value list;
        fvm_value_undefined(&list);
        list.type = FVM_VALUE_NULL;
        if (control.filter_wire.size() > 1)
        {
            FVM_Object *filter_bytes = 0;
            r = fvm_object_create(c, &filter_bytes);
            if (r == FVM_OK)
            {
                r = store_block(c, filter_bytes, 0, control.filter_wire.begin(), control.filter_wire.size());
            }
            if (r != FVM_OK)
            {
                return r;
            }
            list = managed(filter_bytes);
        }
        record->properties["swf_filters"] = list;
    }
    if (control.flags & FVM_SWF_PLACE_HAS_CLIP_ACTIONS)
    {
        if (control.flags & 2)
        {
            FVM_Value symbol = definitions->indexed[control.character];
            if (symbol.type != FVM_VALUE_OBJECT || !symbol.object)
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (symbol.object->properties.find("kind") != symbol.object->properties.end())
            {
                return FVM_UNSUPPORTED;
            }
        }
        FVM_Object *events = 0;
        r = fvm_object_create(c, &events);
        if (r != FVM_OK)
        {
            return r;
        }
        /* [GC:] Link the complete handler container before allocating records and owned code. */
        record->properties["clip_actions"] = managed(events);
        for (size_t i = 0; i < control.events.size(); ++i)
        {
            const FVM_SWFClipAction &action = control.events[i];
            FVM_Object *event = 0;
            r = fvm_object_create(c, &event);
            if (r != FVM_OK)
            {
                return r;
            }
            events->indexed[(unsigned long)i] = managed(event);
            FVM_Value value;
            fvm_value_number(&value, action.events);
            event->properties["events"] = value;
            fvm_value_number(&value, action.key);
            event->properties["key"] = value;
            const FVM_DebugOrigin origin = {debug_image, action.offset, action.size};
            r = store_block(c, event, 0, source.begin() + action.offset, action.size, &origin);
            if (r != FVM_OK)
            {
                return r;
            }
        }
    }
    *out = record;
    return FVM_OK;
}


/* [GC:] EN: Copy size opaque bytes into frames[key] under the context barrier.
 * RU: Скопировать size непрозрачных байтов в frames[key] под барьером контекста. */
static FVM_Result
store_document_bytes(FVM_Context *c, FVM_Object *frames, const char *key, const unsigned char *bytes, size_t size)
{
    FVM_Object *data = 0;
    FVM_Result result = fvm_object_create(c, &data);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Value value;
    for (size_t i = 0; i < size; ++i)
    {
        fvm_value_number(&value, bytes[i]);
        data->indexed[(unsigned long)i] = value;
    }
    fvm_value_number(&value, (double)size);
    data->properties["length"] = value;
    frames->properties[key] = managed(data);
    return FVM_OK;
}


/* [GC:] EN/RU: See timeline.hpp. / См. timeline.hpp. */
FVM_Result build_frames(FVM_Context *c,
                        const fvm_detail::vector<unsigned char> &bytes,
                        const Timeline &timeline,
                        FVM_Object *definitions,
                        FVM_Object **out,
                        size_t *remaining,
                        unsigned long debug_image)
{
    FVM_Object *frames = 0;
    FVM_Result r = fvm_object_create(c, &frames);
    if (r != FVM_OK)
    {
        return r;
    }
    /* [GC:] Store scalar flags and owned UTF-8 in the graph, without executing metadata. */
    if (timeline.document.attributes_present)
    {
        FVM_Value value;
        fvm_value_number(&value, timeline.document.attributes);
        frames->properties["swf_file_attributes"] = value;
    }
    if (timeline.document.protected_movie || timeline.document.script_limits_present)
    {
        FVM_Value value;
        if (timeline.document.protected_movie)
        {
            fvm_value_number(&value, 1);
            frames->properties["swf_protect"] = value;
        }
        if (timeline.document.script_limits_present)
        {
            fvm_value_number(&value, timeline.document.recursion_limit);
            frames->properties["swf_recursion_limit"] = value;
            fvm_value_number(&value, timeline.document.script_timeout);
            frames->properties["swf_script_timeout"] = value;
        }
    }
    if (timeline.document.metadata_present)
    {
        FVM_Value value;
        r = fvm_value_string_bytes(&value, timeline.document.metadata, timeline.document.metadata_size);
        if (r == FVM_OK)
        {
            r = fvm_object_set(c, frames, "swf_metadata", &value);
        }
        if (r != FVM_OK)
        {
            return r;
        }
    }
    size_t next = 0, next_control = 0, next_sound = 0;
    if (timeline.sound_source && timeline.id)
    {
        FVM_Value value;
        fvm_value_number(&value, timeline.id);
        frames->properties["sound_timeline"] = value;
    }
    else if (timeline.sound_source)
    { /* [GC:] ASCII hex retains arbitrary source bytes in the UTF-8 managed/transport graph. */
        if (bytes.size() > ((size_t)-1 - 1) / FVM_MOVIECLIP_SOUND_HEX_PER_BYTE)
        {
            return FVM_OUT_OF_MEMORY;
        }
        const char *digits = "0123456789abcdef";
        fvm_detail::vector<char> hex(bytes.size() * FVM_MOVIECLIP_SOUND_HEX_PER_BYTE + 1);
        for (size_t i = 0; i < bytes.size(); ++i)
        {
            hex[i * FVM_MOVIECLIP_SOUND_HEX_PER_BYTE] = digits[bytes[i] >> FVM_MOVIECLIP_SOUND_NIBBLE_SHIFT];
            hex[i * FVM_MOVIECLIP_SOUND_HEX_PER_BYTE + 1] = digits[bytes[i] & FVM_MOVIECLIP_SOUND_NIBBLE_MASK];
        }
        hex[hex.size() - 1] = 0;
        FVM_Value source;
        fvm_value_string(&source, hex.begin());
        r = fvm_object_set(c, frames, "sound_source", &source);
        if (r != FVM_OK)
        {
            return r;
        }
    }

    if (timeline.document.debugger_tag)
    {
        FVM_Value value;
        fvm_value_number(&value, timeline.document.debugger_tag);
        frames->properties["swf_debugger_tag"] = value;
        r = store_document_bytes(c,
                                 frames,
                                 "swf_debugger_password",
                                 (const unsigned char *)timeline.document.debugger_password,
                                 timeline.document.debugger_password_size);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    if (timeline.document.debug_id)
    {
        r = store_document_bytes(c, frames, "swf_debug_id", timeline.document.debug_id, FVM_SWF_DEBUG_ID_BYTES);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    if (timeline.document.scene_labels)
    {
        r = fvm_swf_store_scene_labels(*frames, timeline.document.scene_labels, timeline.document.scene_label_size,
                                       timeline.frames, remaining);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    for (unsigned int frame = 1; frame <= timeline.frames; ++frame)
    {
        FVM_Object *record = 0, *blocks = 0;
        r = fvm_object_create(c, &record);
        if (r != FVM_OK)
        {
            return r;
        }
        r = fvm_object_create(c, &blocks);
        if (r != FVM_OK)
        {
            return r;
        }
        FVM_Value value;
        fvm_value_string(&value, "00");
        r = fvm_object_set(c, record, "code", &value);
        if (r != FVM_OK)
        {
            return r;
        }
        fvm_value_string(&value, timeline.labels[frame - 1].c_str());
        r = fvm_object_set(c, record, "label", &value);
        if (r != FVM_OK)
        {
            return r;
        }
        /* [GC:] The native-call barrier protects these objects until their frame links exist. */
        record->properties["segments"] = managed(blocks);
        frames->indexed[frame] = managed(record);
        FVM_Object *controls = 0;
        r = fvm_object_create(c, &controls);
        if (r != FVM_OK)
        {
            return r;
        }
        /* [GC:] Controls travel with the frame and retain their referenced symbols. */
        record->properties["controls"] = managed(controls);
        while (next_control < timeline.controls.size() && timeline.controls[next_control].frame == frame)
        {
            FVM_Object *control = 0;
            r = build_control(c, timeline.controls[next_control++], definitions, bytes, debug_image, &control);
            if (r != FVM_OK)
            {
                return r;
            }
            /* [GC:] Publish the control in input order before creating the next one. */
            controls->indexed[(unsigned long)controls->indexed.size()] = managed(control);
        }
        if (next_sound < timeline.sounds.size() && timeline.sounds[next_sound].frame == frame)
        {
            FVM_Object *sounds = 0;
            r = fvm_object_create(c, &sounds);
            if (r != FVM_OK)
            {
                return r;
            }
            /* [GC:] Retain only scalar event ordinals in the already rooted frame graph. */
            record->properties["sounds"] = managed(sounds);
            while (next_sound < timeline.sounds.size() && timeline.sounds[next_sound].frame == frame)
            {
                fvm_value_number(&value, timeline.sounds[next_sound++].ordinal);
                sounds->indexed[(unsigned long)sounds->indexed.size()] = value;
            }
        }
        unsigned long index = 0;
        while (next < timeline.actions.size() && timeline.actions[next].frame == frame)
        {
            const ActionRange &range = timeline.actions[next++];
            const FVM_DebugOrigin origin = {debug_image, range.offset, range.size};
            r = store_block(c, blocks, index++, bytes.begin() + range.offset, range.size, &origin);
            if (r != FVM_OK)
            {
                return r;
            }
        }
    }
    r = build_timeline_stream(c, frames, bytes, timeline.stream, remaining);
    if (r == FVM_OK)
    {
        *out = frames;
    }
    return r;
}
}
