/* FlashVM: Built-in ActionScript objects: movieclip.
 * File: src/standard/movieclip.cpp.
 */
#include "authored_text.hpp"
#include "movieclip_quality.hpp"
#include "movieclip_call_frame_selector.hpp"
#include "movieclip_legacy_options.hpp"
#include "movieclip_dimensions.hpp"
#include "movieclip_location.hpp"
#include "movieclip_content.hpp"
#include "movieclip_content_methods.hpp"
#include "../swf/clip_action_policy.hpp"
#include "flashvm/clip_actions.h"
#include "stage_update.hpp"
#include "../avm2/stage.hpp"
#include "../render/quality_internal.hpp"
#include "../render/movie_raster.hpp"
#include "../render/movie_raster_debug.hpp"
#include "../core/movie_debug/debug_clip_tree.hpp"
#include "../render/movie_layer_capture.hpp"


#include "../core/string_internal.hpp"
#include "movieclip_state.hpp"
#include "movieclip_viewport.hpp"
#include "movieclip_construction.hpp"
#include "constructor_identity.hpp"
#include "movieclip_lockroot.hpp"
#include "movieclip_pointer.hpp"
#include "movieclip_point.hpp"
#include "movieclip_drag.hpp"
#include "movieclip_constants.h"
#include "line_style_constants.h"
#include "clip_filters.hpp"
#include "movieclip_effects.hpp"
#include "movie_loader.hpp"
#include "movieclip_video.hpp"
#include "../render/redraw_outline.hpp"
#include "../swf/video.hpp"
#include "video_class.hpp"
#include "movieclip_morph.hpp"
#include "movieclip_storage.hpp"
#include "movieclip_levels.hpp"
#include "movieclip_path_constants.h"
#include "../avm1/display_property_ids.h"
#include "../avm1/block.hpp"
#include "../core/source_origin.hpp"
#include "../swf/retained_bytes.hpp"
#include "movieclip_button.hpp"
#include "movieclip_scale_grid.hpp"
#include "text_edit.hpp"
#include "text_binding.hpp"
#include "text_html.hpp"
#include "movieclip_scene.hpp"
#include "movieclip_mask.hpp"
#include "movieclip_control_input.hpp"
#include "../swf/import_assets.hpp"
#include "movieclip_tab_focus.hpp"
#include "movieclip_sound.hpp"
#include "transform_scene.hpp"
#include "gradient.hpp"
#include "gradient_constants.h"
#include "bitmap_fill.hpp"
#include "bitmap_draw.hpp"
#include "connection/net_video_access.hpp"
#include "bitmap_state.hpp"
#include "function_state.hpp"
#include "base_state.hpp"
#include "../core/call_scope.hpp"
#include "../core/optional_method.hpp"
#include "../core/depth_order.hpp"
#include "movieclip_order.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../core/execution_work_scope.hpp"
#include "../avm2/domain_resource.hpp"
#include "../avm2/events.hpp"
#include "../avm2/frame_phases.hpp"
#include "../avm2/loader.hpp"
#include "../avm2/scene.hpp"
#include "../avm2/text_snapshot_metrics.hpp"
#include "../avm2/timeline.hpp"
#include "../avm2/timeline_events.hpp"
#include "../avm2/timeline_fields.hpp"
#include "flashvm/property.h"
#include "flashvm/serialization.h"
#include "flashvm/movieclip.h"
#include "flashvm/function.h"
#include "flashvm/standard.h"
#include "flashvm/standard_text.h"
#include "text_display.hpp"
#include "text_embedded_font.hpp"
#include "flashvm/avm1.h"
#include "flashvm/path.h"
#include "flashvm/gc.h"
#include "../core/native_call_guard.hpp"
#include <cmath>
#include <cfloat>
#include <climits>
#include <cstring>
#include <cstdio>
#include <new>
#include <limits>
#include "string_order.hpp"
#include "async_tasks.hpp"

namespace
{ /* Define anonymous enum and its representation. */


enum
{
    CLIP = FVM_RESOURCE_MOVIECLIP,
    CLIP_CLASS = FVM_RESOURCE_MOVIECLIP_CLASS
};

using fvm_movieclip_storage::Slots;
using fvm_movieclip_storage::Properties;
using fvm_movieclip_storage::object;
using fvm_movieclip_storage::number;
using fvm_movieclip_storage::state;
using fvm_movieclip_storage::field;
using fvm_movieclip_storage::private_object;
using fvm_movieclip_storage::parent;
using fvm_movieclip_storage::integer_field;
using fvm_movieclip_storage::depth_field;
using fvm_movieclip_storage::slot_bias;
using fvm_movieclip_storage::slot_key;


/* [GC:] EN: Run pending library initializers with the source root as the receiver.
 * RU: Выполнить ожидающие инициализаторы библиотеки с исходным корнем. */
FVM_Result run_initializers(FVM_Context *c, FVM_Object *data, FVM_ExecutionWorkScope &work);


/* [GC:] EN: Select an imported symbol's source library and initialize its
 * classes before constructing an instance. origin borrows its retained source URL.
 * RU: Выбрать исходную библиотеку импортированного символа и инициализировать
 * её классы перед созданием экземпляра. origin заимствует сохранённый URL. */
FVM_Result prepare_symbol_library(FVM_Context *context, FVM_Object *symbol, FVM_Object *&library, FVM_Value &origin)
{
    fvm_value_undefined(&origin);
    if (symbol->properties.find("import_library") == symbol->properties.end())
    {
        return FVM_OK;
    }
    FVM_Object *data = 0, *root = 0;
    FVM_Result result = private_object(symbol, "import_library", library);
    if (result != FVM_OK || !library || library->owner != context ||
        private_object(library, "root", root) != FVM_OK || state(root, data) != FVM_OK ||
        !root || root->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ExecutionWorkScope work(context);
    result = run_initializers(context, data, work);
    if (result == FVM_OK)
    {
        result = fvm_movieclip_get_source(context, root, &origin);
    }
    return result == FVM_NOT_FOUND ? FVM_OK : result;
}


/* Release a temporary native vector path on every return or allocation exception. */
struct OwnedPath
{
    FVM_Path *path; /* Native geometry owned by this scope, independent of managed scene edges. */


    /* Adopt an already constructed path without allocating memory. */
    explicit OwnedPath(FVM_Path *value) : path(value)
    {
    }


    /* Release native geometry when this render/bounds/hit scope exits. */
    ~OwnedPath()
    {
        fvm_path_destroy(path);
    }

  private:

    /* Prevent accidental duplicate ownership of the same native path. */
    OwnedPath(const OwnedPath &);
    /* Prevent assignment from transferring ownership implicitly. */
    OwnedPath &operator=(const OwnedPath &);
};


/* Distinguish internal static display nodes from script-visible MovieClip instances. */
bool static_art(FVM_Object *o)
{
    FVM_Object *data = 0;
    FVM_Value value;
    return state(o, data) == FVM_OK && field(data, "static_art", value) == FVM_OK && value.type == FVM_VALUE_NUMBER &&
           value.number == 1;
}


/* Identify a solid-shape definition without interpreting an absent legacy kind marker. */
bool shape_symbol(FVM_Object *o)
{
    FVM_Value value;
    return o && field(o, "kind", value) == FVM_OK && value.type == FVM_VALUE_NUMBER && value.number == 2;
}


/* Compute and return numeric. */
FVM_Result numeric(FVM_Context *c, FVM_Object *o, const char *name, double &out)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Value v;
    FVM_Result r = fvm_object_get(c, o, name, &v);
    if (r != FVM_OK)
    {
        return r;
    }
    r = fvm_value_to_number(c, &v, &out);
    return r != FVM_OK ? r : out == out && std::fabs(out) <= DBL_MAX ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* Compute and return args. */
FVM_Result args(FVM_Context *c, unsigned int n, const FVM_Value *a, unsigned int i, double fallback, double &out)
{
    if (i >= n)
    {
        out = fallback;
        return FVM_OK;
    }
    FVM_Result r = fvm_value_to_number(c, a + i, &out);
    return r != FVM_OK ? r : out == out && std::fabs(out) <= DBL_MAX ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* Convert finite RGB numbers to the unsigned 24-bit paint domain before narrowing casts. */
unsigned long packed_rgb(double value)
{
    double reduced = std::fmod(value < 0 ? std::ceil(value) : std::floor(value), 16777216.0);
    if (reduced < 0)
    {
        reduced += 16777216.0;
    }
    return (unsigned long)reduced;
}


/* [GC:] Upgrade a legacy child table atomically, preserving all existing object edges. */
FVM_Result ensure_slot_bias(FVM_Object *data, FVM_Object *children)
{
    unsigned long bias = 0;
    FVM_Result r = slot_bias(data, bias);
    if (r != FVM_OK || bias)
    {
        return r;
    }
    Slots next;
    for (Slots::iterator i = children->indexed.begin(); i != children->indexed.end(); ++i)
    {
        if (i->first > FVM_MOVIECLIP_MAX_PUBLIC_DEPTH)
        {
            return FVM_INVALID_ARGUMENT;
        }
        /* [GC:] Copy the same children; migration must not clone or detach live instances. */
        next[i->first + FVM_MOVIECLIP_CHILD_SLOT_BIAS] = i->second;
    }
    data->properties["slot_bias"] = number(FVM_MOVIECLIP_CHILD_SLOT_BIAS);
    children->indexed.swap(next);
    return FVM_OK;
}


/* Compute and return make. */


/* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
FVM_Result make(FVM_Context *c,
                const char *name,
                unsigned int frames,
                FVM_Object *proto,
                /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                FVM_Object **out)
/* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
{ /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (!frames || frames > FVM_MOVIECLIP_MAX_FRAMES)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return FVM_INVALID_ARGUMENT;
    }


    /* Initialization / Инициализация локального состояния. */
    /* Custom prototype setters must not collect a partially constructed tree. */


    /* [GC:] Защищаем время выполнения нативного обработчика от повторного входа в сборщик. */
    FVM_NativeCallGuard construction(c);
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_Object *o = 0, *data = 0, *children = 0, *paths = 0, *timeline = 0;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_Result r = fvm_object_create(c, &o);
    /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (r != FVM_OK)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return r;
    }
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    r = fvm_object_create(c, &data);
    /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (r != FVM_OK)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return r;
    }
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    r = fvm_object_create(c, &children);
    /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (r != FVM_OK)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return r;
    }
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    r = fvm_object_create(c, &paths);
    /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (r != FVM_OK)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return r;
    }
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    r = fvm_object_create(c, &timeline);
    /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (r != FVM_OK)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return r;
    }

    /* Computation / Вычисление и обновление состояния. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    o->resource_kind = CLIP;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    o->prototype = proto;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    o->resource_result_valid = true;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    o->resource_result = object(data);
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties["parent"] = object(0);
    /* A new native root/instance has never been detached, even without a parent. */
    data->properties["detached"] = number(FVM_MOVIECLIP_ATTACHED_STATE);
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties["children"] = object(children);
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties["paths"] = object(paths);
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties["frames"] = object(timeline);
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties["frame"] = number(1);
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties["total"] = number(frames);
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties["playing"] = number(1);
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties["entered"] = number(0);
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties["depth"] = number(0);
    /* Biased slots place authored SWF depths below dynamic ActionScript depths. */
    data->properties["slot_bias"] = number(FVM_MOVIECLIP_CHILD_SLOT_BIAS);
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties["cx"] = number(0);
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties["cy"] = number(0);
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties["fill"] = number(0);
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties["rgb"] = number(0);
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties["alpha"] = number(100);
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties["stroke"] = number(0);
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties["width"] = number(0);
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties["lineRgb"] = number(0);
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties["lineAlpha"] = number(100);
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    data->properties["active"] = object(0);

    /* Initialization / Инициализация локального состояния. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    const char *keys[] = {"_x",
                          "_y",
                          "_xscale",
                          "_yscale",
                          "_rotation",
                          /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                          "_alpha",
                          "_visible",
                          "enabled",
                          "useHandCursor"};
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    const double defaults[] = {0, 0, 100, 100, 0, 100, 1, 1, 1};
    /* [GC:] Обходим корни, ссылки или записи кучи в этой фазе сборки. */
    for (unsigned int i = 0; i < 9; ++i)
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        o->properties[keys[i]] = number(defaults[i]);
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        o->attributes[keys[i]] = 1;
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    }

    /* Initialization / Инициализация локального состояния. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_Value text;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_value_string(&text, name);
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    r = fvm_object_set(c, o, "_name", &text);
    /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (r != FVM_OK)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return r;
    }

    /* Computation / Вычисление и обновление состояния. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    o->attributes["_name"] = 1;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    *out = o;
    /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
    return FVM_OK;
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
}


/* Read parent. */
FVM_Result parent_get(FVM_Context *c, FVM_Object *o, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    FVM_Object *p = 0;
    FVM_Result status = fvm_movieclip_avm1_parent(c, o, &p);
    if (status == FVM_OK)
    {
        FVM_Object *data = 0;
        if (!p && state(o, data) == FVM_OK && data->properties.find(FVM_MOVIECLIP_LEVEL_KEY) != data->properties.end())
        {
            fvm_value_undefined(out);
        }
        else
        {
            *out = object(p);
        }
    }
    return status;
}


/* [GC:] Resolve the versioned native root, retaining loaded removed-instance ancestry. */
FVM_Result root_get(FVM_Context *c, FVM_Object *o, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    unsigned int depth = 0;
    for (;;)
    {
        if (++depth > FVM_MOVIECLIP_ROOT_MAX_ANCESTORS)
        {
            return FVM_INVALID_ARGUMENT;
        }
        bool locked = false;
        FVM_Result status = fvm_movieclip_root_locked(c, o, &locked);
        if (status != FVM_OK)
        {
            return status;
        }
        if (locked)
        {
            break;
        }
        FVM_Object *p = 0;
        status = fvm_movieclip_avm1_parent(c, o, &p);
        if (status != FVM_OK)
        {
            return status;
        }
        if (!p)
        {
            break;
        }
        o = p;
    }
    *out = object(o);
    return FVM_OK;
}


/* [GC:] Read frame. */
FVM_Result frame_get(FVM_Context *, FVM_Object *o, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *data = 0;
    FVM_Result r = state(o, data);
    return r == FVM_OK ? field(data, "frame", *out) : r;
}


/* Read total. */
FVM_Result total_get(FVM_Context *, FVM_Object *o, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *data = 0;
    FVM_Result r = state(o, data);
    return r == FVM_OK ? field(data, "total", *out) : r;
}


/* Build counted dot/slash display paths without invoking replaceable _name accessors. */
FVM_Result display_path(FVM_Context *c, FVM_Object *clip, FVM_Value *out, bool slash)
{
    if (!c || !clip || clip->owner != c || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        fvm_detail::vector<fvm_detail::string> names;
        FVM_Object *cursor = clip, *root = clip;
        unsigned int visited = 0;
        while (cursor)
        {
            if (++visited > FVM_MOVIECLIP_PATH_MAX_VISITS)
            {
                return FVM_ERROR;
            }
            FVM_Object *data = 0;
            FVM_Result status = state(cursor, data);
            if (status != FVM_OK)
            {
                return status;
            }
            FVM_Object *next = parent(cursor);
            if (!next)
            {
                root = cursor;
                break;
            }
            FVM_Value name;
            status = field(cursor, "_name", name);
            if (status != FVM_OK || name.type != FVM_VALUE_STRING)
            {
                return FVM_INVALID_ARGUMENT;
            }
            names.push_back(fvm_detail::string(name.string, fvm_string_size(name)));
            cursor = next;
        }
        FVM_Object *data = 0;
        long level = 0;
        FVM_Result status = state(root, data);
        if (status == FVM_OK && data->properties.find(FVM_MOVIECLIP_LEVEL_KEY) != data->properties.end())
        {
            unsigned long number = 0;
            status = integer_field(data, FVM_MOVIECLIP_LEVEL_KEY, FVM_AVM1_MOVIE_LEVEL_MAX, number);
            level = static_cast<long>(number);
        }
        else if (status == FVM_OK)
        {
            status = depth_field(data, level);
        }
        if (status != FVM_OK)
        {
            return status;
        }
        fvm_detail::vector<char> bytes;
        if (!slash || (level && !names.empty()))
        {
            char prefix[FVM_MOVIECLIP_PATH_LEVEL_PREFIX_BYTES];
            std::sprintf(prefix, "_level%ld", level);
            for (size_t i = 0; prefix[i]; ++i)
            {
                bytes.push_back(prefix[i]);
            }
        }
        if (slash && names.empty())
        {
            bytes.push_back('/');
        }
        for (size_t i = names.size(); i > 0; --i)
        {
            bytes.push_back(slash ? '/' : '.');
            for (size_t j = 0; j < names[i - 1].size(); ++j)
            {
                bytes.push_back(names[i - 1][j]);
            }
        }
        FVM_Value borrowed;
        status = fvm_value_string_bytes(&borrowed, bytes.begin(), bytes.size());
        /* [GC:] Copy the complete counted path to context-owned string storage. */
        return status == FVM_OK ? fvm_value_to_string(c, &borrowed, out) : status;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* Return the slash-syntax _target property independently from MovieClip.toString. */
FVM_Result target(FVM_Context *c, FVM_Object *o, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    return display_path(c, o, out, true);
}


/* Return the default dot-syntax MovieClip string used by the built-in method. */
FVM_Result clip_string(FVM_Context *c, FVM_Object *o, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    return fvm_movieclip_reference_string(c, o, out);
}


/* [GC:] EN: Text slots expose their attached TextField while keeping the internal clip private.
 * RU: Текстовая глубина показывает TextField и скрывает внутренний клип. */
FVM_Object *display_value(FVM_Object *child)
{
    FVM_Object *data = 0;
    FVM_Value field_value;
    if (state(child, data) == FVM_OK && field(data, "text_field", field_value) == FVM_OK &&
        field_value.type == FVM_VALUE_OBJECT && field_value.object && field_value.object->owner == child->owner &&
        field_value.object->resource_kind == FVM_RESOURCE_TEXT_FIELD)
    {
        return field_value.object;
    }
    return child;
}


/* [GC:] Publish a prepared child atomically, detaching any old instance at the depth. */
FVM_Result publish_child(FVM_Context *c, FVM_Object *o, FVM_Object *child, const char *name, long depth)
{
    FVM_Object *data = 0, *children = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    r = private_object(data, "children", children);
    if (r != FVM_OK)
    {
        return r;
    }
    if (depth < 0)
    {
        r = ensure_slot_bias(data, children);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    unsigned long key = 0;
    r = slot_key(data, depth, key);
    if (r != FVM_OK)
    {
        return r;
    }
    FVM_Object *child_data = child->resource_result.object;

    /* [GC:] Native clips already have these slots. Stage a copy only for older objects. */
    Properties attached;
    Properties &child_fields = child_data->properties;
    Properties::iterator child_parent = child_fields.find("parent");
    Properties::iterator child_depth = child_fields.find("depth");
    Properties::iterator child_detached = child_fields.find("detached");
    if (child_parent == child_fields.end() || child_depth == child_fields.end() || child_detached == child_fields.end())
    {
        attached = child_fields;
        attached["parent"] = object(0);
        attached["depth"] = number(0);
        attached["detached"] = number(FVM_MOVIECLIP_ATTACHED_STATE);
        child_parent = attached.find("parent");
        child_depth = attached.find("depth");
        child_detached = attached.find("detached");
    }

    /* Initialization / Инициализация локального состояния. */
    Slots next = children->indexed;
    fvm_detail::map<fvm_detail::string, FVM_Value> props = o->properties;
    Slots::iterator old = children->indexed.find(key);
    FVM_Object *replaced =
        old != children->indexed.end() && old->second.type == FVM_VALUE_OBJECT ? old->second.object : 0;
    if (replaced)
    {
        FVM_Value old_name;
        fvm_value_undefined(&old_name);
        if (field(replaced, "_name", old_name) == FVM_OK && old_name.type == FVM_VALUE_STRING)
        {


            /* Preserve embedded NUL bytes when removing the replaced child's binding. */
            fvm_detail::string binding(old_name.string, fvm_string_size(old_name));
            fvm_detail::map<fvm_detail::string, FVM_Value>::iterator p = props.find(binding);
            if (p != props.end() && p->second.type == FVM_VALUE_OBJECT && p->second.object == display_value(replaced))
            {
                props.erase(binding);
            }
        }
    }
    next[key] = object(child);
    FVM_Object *published = display_value(child);
    if ((published != child || !static_art(child)) && props.find(name) == props.end())
    {
        props[name] = object(published);
    }
    /* [GC:] Stage detachment before publishing anything; OOM must preserve the old child graph. */
    FVM_Object *old_data = 0;
    Properties detached;
    if (replaced && replaced != child && state(replaced, old_data) == FVM_OK)
    { /* [GC:] Copy the previous node's retained links before dropping its parent edge. */
        detached = old_data->properties;
        /* [GC:] Preserve the loaded old instance's ancestry in the same atomic replacement. */
        if (c->swf_loaded && parent(replaced))
        {
            detached["avm1_parent"] = object(parent(replaced));
        }
        /* [GC:] Physical detachment is independent of retained AVM1 provenance. */
        detached["parent"] = object(0);
        detached["detached"] = number(FVM_MOVIECLIP_DETACHED_STATE);
        detached["playing"] = number(FVM_MOVIECLIP_PLAYBACK_STOPPED);
    }

    /* [GC:] All following swaps publish prepared ownership maps without allocating. */
    if (old_data)
    {
        old_data->properties.swap(detached);
        fvm_movieclip_forget_mask(replaced);
    }
    child_parent->second = object(o);
    child_depth->second = number(depth);
    child_detached->second = number(FVM_MOVIECLIP_ATTACHED_STATE);
    if (!attached.empty())
    {
        child_data->properties.swap(attached);
    }
    children->indexed.swap(next);
    o->properties.swap(props);
    return FVM_OK;
}

#include "movieclip_text_attach.inc"

/* Validate counted string arguments before using the current NUL-terminated name model. */
FVM_Result clip_name(FVM_Context *c, const FVM_Value *input, FVM_Value &name)
{
    FVM_Result r = fvm_value_to_string(c, input, &name);
    if (r != FVM_OK)
    {
        return r;
    }
    return std::memchr(name.string, 0, fvm_string_size(name)) ? FVM_INVALID_ARGUMENT : FVM_OK;
}


/* Create an empty child while retaining its parent's optional SWF resource library. */
FVM_Result create_child(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)
{
    if (n < 2)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *data = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    FVM_Value name;
    r = clip_name(c, a, name);
    if (r != FVM_OK)
    {
        return r;
    }
    double depth = 0;
    r = args(c, n, a, 1, 0, depth);
    if (r != FVM_OK)
    {
        return r;
    }
    if (depth < FVM_MOVIECLIP_MIN_PUBLIC_DEPTH || depth > FVM_MOVIECLIP_MAX_PUBLIC_DEPTH || depth != std::floor(depth))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *child = 0, *proto = o->prototype;
    FVM_Value library;
    bool imported = field(data, "library", library) == FVM_OK;
    if (imported)
    {
        if (library.type != FVM_VALUE_OBJECT || !library.object)
        {
            return FVM_INVALID_ARGUMENT;
        }
        r = private_object(library.object, "prototype", proto);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    /* [GC:] Native dispatch protects the new child before its parent edge is installed. */
    r = make(c, name.string, 1, proto, &child);
    if (r != FVM_OK)
    {
        return r;
    }
    /* [GC:] Empty descendants retain the library so attachMovie can resolve linkage names. */
    if (imported)
    {
        child->resource_result.object->properties["library"] = library;
    }
    r = publish_child(c, o, child, name.string, (long)depth);
    if (r == FVM_OK)
    {
        *out = object(child);
    }
    return r;
}


/* Copy enumerable initObject properties, invoking getters/setters on their actual receivers. */
FVM_Result initialize_child(FVM_Context *c, FVM_Object *child, const FVM_Value &initial)
{
    if (initial.type != FVM_VALUE_OBJECT)
    {
        return FVM_OK;
    }
    FVM_Object *keys = 0;
    FVM_Result r = fvm_object_enumerate(c, initial.object, 1, &keys);
    if (r != FVM_OK)
    {
        return r;
    }
    /* [GC:] The native-call barrier retains this temporary key snapshot across accessor calls. */
    Slots snapshot = keys->indexed;
    for (Slots::iterator i = snapshot.begin(); i != snapshot.end(); ++i)
    {
        if (i->second.type != FVM_VALUE_STRING || std::memchr(i->second.string, 0, fvm_string_size(i->second)))
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Value value;
        r = fvm_object_get(c, initial.object, i->second.string, &value);
        if (r == FVM_OK)
        {
            r = fvm_object_set(c, child, i->second.string, &value);
        }
        if (r != FVM_OK)
        {
            return r;
        }
    }
    return FVM_OK;
}


/* Initialize a published instance, then call its class constructor without replacing the clip. */
FVM_Result
finish_instance(FVM_Context *c, FVM_Object *child, FVM_Object *constructor, const FVM_Value *initial, FVM_Value *out)
{
    FVM_Result r = initial ? initialize_child(c, child, *initial) : FVM_OK;
    if (r != FVM_OK)
    {
        return r;
    }
    if (constructor)
    {


        /* [GC:] Retain constructor/owner metadata across super calls and exception unwinding. */
        FVM_CallScope scope(c, constructor, constructor, child->prototype);
        /* The symbol movie controls constructor identities even when caller SWF differs. */
        unsigned int movie_version = 0;
        r = fvm_movieclip_movie_version(c, child, &movie_version);
        if (r == FVM_OK)
        {
            r = fvm_function_define_constructor(c, child, constructor, movie_version);
        }
        if (r != FVM_OK)
        {
            return r;
        }
        FVM_Value ignored;
        r = fvm_function_invoke(c, constructor, child, 0, 0, &ignored);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    *out = object(child);
    return FVM_OK;
}


/* Attach an exported sprite with independent playback and optional registered class/initObject. */
FVM_Result attach_movie(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)
{
    fvm_value_undefined(out);
    if (n < 3)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *data = 0, *library = 0, *names = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    if (data->properties.find("library") == data->properties.end())
    {
        return FVM_OK;
    }
    r = private_object(data, "library", library);
    if (r != FVM_OK)
    {
        return r;
    }
    r = private_object(library, "exports", names);
    if (r != FVM_OK)
    {
        return r;
    }
    FVM_Value linkage, name;
    r = clip_name(c, a, linkage);
    if (r == FVM_OK)
    {
        r = clip_name(c, a + 1, name);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    fvm_detail::map<fvm_detail::string, FVM_Value>::iterator entry = names->properties.find(linkage.string);
    if (entry == names->properties.end())
    {
        return FVM_OK;
    }
    if (entry->second.type != FVM_VALUE_OBJECT || !entry->second.object)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *definition = entry->second.object, *frames = 0;
    if (shape_symbol(definition))
    {
        return FVM_OK;
    }
    FVM_Value origin;
    r = prepare_symbol_library(c, definition, library, origin);
    if (r != FVM_OK)
    {
        return r;
    }
    unsigned long total = 0;
    r = integer_field(definition, "total", FVM_MOVIECLIP_MAX_FRAMES, total);
    if (r == FVM_OK)
    {
        r = private_object(definition, "frames", frames);
    }
    if (r != FVM_OK || !total)
    {
        return FVM_INVALID_ARGUMENT;
    }
    double depth = 0;
    r = args(c, n, a, 2, 0, depth);
    if (r != FVM_OK)
    {
        return r;
    }
    if (depth < FVM_MOVIECLIP_MIN_PUBLIC_DEPTH || depth > FVM_MOVIECLIP_MAX_PUBLIC_DEPTH || depth != std::floor(depth))
    {
        return FVM_INVALID_ARGUMENT;
    }

    FVM_Object *proto = 0, *constructor = 0;
    r = fvm_movieclip_sprite_class(c, library, linkage.string, proto, constructor);
    if (r != FVM_OK)
    {
        return r;
    }
    FVM_Object *child = 0;
    r = make(c, name.string, (unsigned int)total, proto, &child);
    if (r != FVM_OK)
    {
        return r;
    }
    r = fvm_movieclip_copy_symbol_frames(child, frames);
    if (r != FVM_OK)
    {
        return r;
    }
    child->resource_result.object->properties["library"] = object(library);
    if (origin.type == FVM_VALUE_STRING)
    {
        child->resource_result.object->properties["source_base"] = origin;
    }
    r = fvm_object_set(c, child->resource_result.object, "linkage", &linkage);
    if (r != FVM_OK)
    {
        return r;
    }
    r = publish_child(c, o, child, name.string, (long)depth);
    if (r != FVM_OK)
    {
        return r;
    }
    return finish_instance(c, child, constructor, n > 3 ? a + 3 : 0, out);
}


/* Duplicate a sibling at frame 1 with copied display/drawing state and fresh dynamic properties. */
FVM_Result duplicate_instance(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)
{
    fvm_value_undefined(out);
    if (n < FVM_MOVIECLIP_DUPLICATE_REQUIRED_ARGUMENTS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *data = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    if (c->avm2_domains && fvm_avm2_timeline_domain(data))
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Object *p = parent(o);
    if (!p)
    {
        return FVM_OK;
    }
    FVM_Value name;
    r = clip_name(c, a + FVM_MOVIECLIP_DUPLICATE_NAME_INDEX, name);
    if (r != FVM_OK)
    {
        return r;
    }
    double depth = 0;
    r = args(c, n, a, FVM_MOVIECLIP_DUPLICATE_DEPTH_INDEX, 0, depth);
    if (r != FVM_OK)
    {
        return r;
    }
    if (depth < FVM_MOVIECLIP_MIN_PUBLIC_DEPTH || depth > FVM_MOVIECLIP_MAX_PUBLIC_DEPTH || depth != std::floor(depth))
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned long total = 0;
    FVM_Object *frames = 0;
    r = integer_field(data, "total", FVM_MOVIECLIP_MAX_FRAMES, total);
    if (r == FVM_OK)
    {
        r = private_object(data, "frames", frames);
    }
    if (r != FVM_OK || !total)
    {
        return FVM_INVALID_ARGUMENT;
    }

    FVM_Object *proto = o->prototype, *constructor = 0, *library = 0;
    FVM_Value linkage;
    bool imported = data->properties.find("library") != data->properties.end();
    bool has_linkage = data->properties.find("linkage") != data->properties.end();
    if (imported)
    {
        r = private_object(data, "library", library);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    if (has_linkage)
    {
        r = field(data, "linkage", linkage);
        if (r != FVM_OK || !library || linkage.type != FVM_VALUE_STRING)
        {
            return FVM_INVALID_ARGUMENT;
        }
        r = fvm_movieclip_sprite_class(c, library, linkage.string, proto, constructor);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    FVM_Object *child = 0, *child_frames = 0;
    r = make(c, name.string, (unsigned int)total, proto, &child);
    if (r != FVM_OK)
    {
        return r;
    }
    r = private_object(child->resource_result.object, "frames", child_frames);
    if (r != FVM_OK)
    {
        return r;
    }
    /* [GC:] Frame definitions remain shared, while the duplicate owns its replaceable table. */
    child->movieclip_duplicate = true;
    child_frames->indexed = frames->indexed;
    fvm_movieclip_sound_copy_binding(frames, child_frames);
    fvm_movieclip_copy_content_record(data, child->resource_result.object);
    /* [GC:] Retain the resource library for future descendant attachments and serialization. */
    if (library)
    {
        child->resource_result.object->properties["library"] = object(library);
    }
    /* [GC:] Authored placement handlers are immutable records; duplicates retain their table
     * while later placement updates replace only the receiving instance's edge. */
    if (data->properties.find("clip_actions") != data->properties.end())
    {
        child->resource_result.object->properties["clip_actions"] = data->properties["clip_actions"];
    }
    if (has_linkage)
    {
        r = fvm_object_set(c, child->resource_result.object, "linkage", &linkage);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    const char *display[] = {
        "_x", "_y", "_xscale", "_yscale", "_rotation", "_alpha", "_visible", "enabled", "useHandCursor"};
    for (size_t i = 0; i < sizeof(display) / sizeof(display[0]); ++i)
    {
        FVM_Value value;
        r = fvm_object_get(c, o, display[i], &value);
        if (r == FVM_OK)
        {
            r = fvm_object_set(c, child, display[i], &value);
        }
        if (r != FVM_OK)
        {
            return r;
        }
    }
    /* [GC:] Color records are immutable; copies retain the record while owning their alpha field.
     */
    if (data->properties.find("swf_color") != data->properties.end())
    {
        child->resource_result.object->properties["swf_color"] = data->properties["swf_color"];
    }
    if (data->properties.find("basis_x") != data->properties.end())
    {
        child->resource_result.object->properties["basis_x"] = data->properties["basis_x"];
        child->resource_result.object->properties["basis_y"] = data->properties["basis_y"];
    }
    r = fvm_movieclip_copy_drawing(c, data, child->resource_result.object);
    if (r != FVM_OK)
    {
        return r;
    }
    r = publish_child(c, p, child, name.string, (long)depth);
    if (r != FVM_OK)
    {
        return r;
    }
    return finish_instance(c,
                           child,
                           constructor,
                           n > FVM_MOVIECLIP_DUPLICATE_INITIAL_INDEX ? a + FVM_MOVIECLIP_DUPLICATE_INITIAL_INDEX : 0,
                           out);
}


/* Keep the stable script callback while sharing explicit construction with generated bodies. */
FVM_Result duplicate_movie(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)
{
    fvm_value_undefined(out);
    if (n < FVM_MOVIECLIP_DUPLICATE_REQUIRED_ARGUMENTS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return fvm_exec_duplicate_clip(c,
                                   o,
                                   a + FVM_MOVIECLIP_DUPLICATE_NAME_INDEX,
                                   a + FVM_MOVIECLIP_DUPLICATE_DEPTH_INDEX,
                                   n > FVM_MOVIECLIP_DUPLICATE_INITIAL_INDEX ? a + FVM_MOVIECLIP_DUPLICATE_INITIAL_INDEX
                                                                             : 0,
                                   out);
}


/* Adapt the stable native callback signature to the shared forced-detachment operation. */
FVM_Result remove(FVM_Context *c, FVM_Object *o, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result status = fvm_movieclip_scene_remove(c, o);
    if (status == FVM_OK)
    {
        fvm_value_undefined(out);
    }
    return status;
}


/* Read depth. */
FVM_Result get_depth(FVM_Context *, FVM_Object *o, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *data = 0;
    FVM_Result r = state(o, data);
    return r == FVM_OK ? field(data, "depth", *out) : r;
}


/* Compute and return next depth. */
FVM_Result next_depth(FVM_Context *, FVM_Object *o, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *data = 0, *children = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    r = private_object(data, "children", children);
    if (r != FVM_OK)
    {
        return r;
    }
    unsigned long next = 0, bias = 0;
    r = slot_bias(data, bias);
    if (r != FVM_OK)
    {
        return r;
    }
    for (Slots::iterator i = children->indexed.begin(); i != children->indexed.end(); ++i)
    {
        if (i->first > FVM_MOVIECLIP_MAX_PUBLIC_DEPTH + bias)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (i->first >= bias && i->first - bias >= next)
        {
            next = i->first - bias + 1;
        }
    }
    fvm_value_number(out, next);
    return FVM_OK;
}


/* Compute and return at depth. */
FVM_Result at_depth(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *data = 0, *children = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    r = private_object(data, "children", children);
    if (r != FVM_OK)
    {
        return r;
    }
    double depth = 0;
    r = args(c, n, a, 0, 0, depth);
    if (r != FVM_OK || depth < FVM_MOVIECLIP_MIN_PUBLIC_DEPTH || depth > FVM_MOVIECLIP_MAX_PUBLIC_DEPTH ||
        depth != std::floor(depth))
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned long key = 0;
    r = slot_key(data, (long)depth, key);
    if (r == FVM_NOT_FOUND)
    {
        fvm_value_undefined(out);
        return FVM_OK;
    }
    if (r != FVM_OK)
    {
        return r;
    }
    Slots::iterator i = children->indexed.find(key);
    if (i == children->indexed.end())
    {
        fvm_value_undefined(out);
    }
    else
    {
        *out = i->second;
        if (out->type == FVM_VALUE_OBJECT)
        {
            FVM_Object *child = out->object;
            FVM_Object *published = display_value(child);
            if (published == child && static_art(child))
            {
                fvm_value_undefined(out);
            }
            else
            {
                *out = object(published);
            }
        }
    }
    return FVM_OK;
}


/* Exchange depths. */
FVM_Result swap_depths(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)
{
    if (!n || !parent(o))
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *data = 0, *pd = 0, *children = 0, *other = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    r = state(parent(o), pd);
    if (r != FVM_OK)
    {
        return r;
    }
    r = private_object(pd, "children", children);
    if (r != FVM_OK)
    {
        return r;
    }
    long old = 0;
    unsigned long old_key = 0, desired_key = 0;
    r = depth_field(data, old);
    if (r != FVM_OK)
    {
        return r;
    }
    double desired = 0;
    if (a[0].type == FVM_VALUE_OBJECT)
    {
        other = a[0].object;
        if (parent(other) != parent(o))
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Object *od = 0;
        long d = 0;
        r = state(other, od);
        if (r != FVM_OK)
        {
            return r;
        }
        r = depth_field(od, d);
        if (r != FVM_OK)
        {
            return r;
        }
        desired = d;
    }
    else
    {
        r = args(c, n, a, 0, 0, desired);
        if (r != FVM_OK || desired < FVM_MOVIECLIP_MIN_PUBLIC_DEPTH || desired > FVM_MOVIECLIP_MAX_PUBLIC_DEPTH ||
            desired != std::floor(desired))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    r = ensure_slot_bias(pd, children);
    if (r != FVM_OK)
    {
        return r;
    }
    r = slot_key(pd, old, old_key);
    if (r == FVM_OK)
    {
        r = slot_key(pd, (long)desired, desired_key);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    if (!other)
    {
        Slots::iterator i = children->indexed.find(desired_key);
        if (i != children->indexed.end())
        {
            if (i->second.type != FVM_VALUE_OBJECT)
            {
                return FVM_INVALID_ARGUMENT;
            }
            other = i->second.object;
        }
    }
    if (desired_key == old_key)
    {
        fvm_value_undefined(out);
        return FVM_OK;
    }
    Slots next = children->indexed;


    /* Computation / Вычисление и обновление состояния. */
    next.erase(old_key);
    next[desired_key] = object(o);
    if (other && other != o)
    {
        next[old_key] = object(other);
    }
    if (other && other != o)
    {
        FVM_Object *od = 0;
        r = state(other, od);
        if (r != FVM_OK)
        {
            return r;
        }
        od->properties["depth"] = number(old);
        if (od->properties.find("scene_token") != od->properties.end())
        {
            od->properties["scene_token"] = number(0);
        }
    }

    /* Computation / Вычисление и обновление состояния. */
    data->properties["depth"] = number(desired);
    if (data->properties.find("scene_token") != data->properties.end())
    {
        data->properties["scene_token"] = number(0);
    }
    children->indexed.swap(next);
    fvm_value_undefined(out);
    return FVM_OK;
}


/* Compute and return identity. */
FVM_Affine identity()
{
    FVM_Affine m;

    /* Computation / Вычисление и обновление состояния. */
    m.xx = m.yy = 1;
    m.xy = m.yx = m.x0 = m.y0 = 0;
    return m;
}


/* Compute and return multiply. */
FVM_Affine multiply(const FVM_Affine &a, const FVM_Affine &b)
{
    FVM_Affine m;

    /* Computation / Вычисление и обновление состояния. */
    m.xx = a.xx * b.xx + a.xy * b.yx;
    m.xy = a.xx * b.xy + a.xy * b.yy;
    m.yx = a.yx * b.xx + a.yy * b.yx;
    m.yy = a.yx * b.xy + a.yy * b.yy;
    m.x0 = a.xx * b.x0 + a.xy * b.y0 + a.x0;
    m.y0 = a.yx * b.x0 + a.yy * b.y0 + a.y0;
    return m;
}


/* Compose one local affine transform while preserving an authored skew basis. */
FVM_Result local_matrix(FVM_Context *c, FVM_Object *o, FVM_Affine &out)
{
    double x = 0, y = 0, sx = 0, sy = 0, rotation = 0;
    FVM_Result r = numeric(c, o, "_x", x);
    if (r == FVM_OK)
    {
        r = numeric(c, o, "_y", y);
    }
    if (r == FVM_OK)
    {
        r = numeric(c, o, "_xscale", sx);
    }
    if (r == FVM_OK)
    {
        r = numeric(c, o, "_yscale", sy);
    }
    if (r == FVM_OK)
    {
        r = numeric(c, o, "_rotation", rotation);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    FVM_Object *data = 0;
    r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    double bx = 0, by = 1;
    if (data->properties.find("basis_x") != data->properties.end())
    {
        r = numeric(c, data, "basis_x", bx);
        if (r == FVM_OK)
        {
            r = numeric(c, data, "basis_y", by);
        }
        if (r != FVM_OK)
        {
            return r;
        }
    }
    double radians =
        std::fmod(rotation, FVM_MOVIECLIP_DEGREES_PER_TURN) * std::acos(-1.0) / FVM_MOVIECLIP_DEGREES_PER_HALF_TURN;
    double cs = std::cos(radians), sn = std::sin(radians);
    out.xx = cs * sx / 100;
    out.yx = sn * sx / 100;
    out.xy = (cs * bx - sn * by) * sy / 100;
    out.yy = (sn * bx + cs * by) * sy / 100;
    out.x0 = x;
    out.y0 = y;
    return FVM_OK;
}


/* Compute a vector length without squaring extremely large or tiny components. */
double vector_length(double x, double y)
{
    x = std::fabs(x);
    y = std::fabs(y);
    if (x < y)
    {
        double temporary = x;
        x = y;
        y = temporary;
    }
    if (!x)
    {
        return 0;
    }
    double ratio = y / x;
    return x * std::sqrt(1 + ratio * ratio);
}


/* EN: Resolve width in the measurement space of world. One-axis modes use the
 * signed component of the transformed unit diagonal as in Flash Player 8.
 * RU: Вычислить толщину в координатах world. Одноосевые режимы используют
 * знаковую компоненту преобразованной единичной диагонали, как Flash Player 8. */
double stroke_width(double width, const FVM_Affine &world, unsigned scale_mode)
{
    if (!width)
    {
        return 1;
    }
    if (scale_mode == FVM_STROKE_SCALE_NONE)
    {
        return width;
    }
    if (scale_mode != FVM_STROKE_SCALE_NORMAL)
    {
        const double scale = scale_mode == FVM_STROKE_NO_HORIZONTAL_SCALE ?
            world.yx + world.yy : world.xx + world.xy;
        const double effective = width * scale;
        return width > 0 && effective < 1 ? 1 : effective;
    }
    const double scale = vector_length(world.xx, world.yx) / 2 + vector_length(world.xy, world.yy) / 2;
    return width * scale;
}


/* Update native display components from an affine matrix without losing reflection or shear. */
FVM_Result apply_matrix(FVM_Object *o, const FVM_Affine &matrix)
{
    const double components[] = {matrix.xx, matrix.yx, matrix.xy, matrix.yy, matrix.x0, matrix.y0};
    for (unsigned int i = 0; i < 6; ++i)
    {
        if (!(components[i] == components[i]) || std::fabs(components[i]) > DBL_MAX)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    double sx = vector_length(matrix.xx, matrix.yx);
    double sy = vector_length(matrix.xy, matrix.yy);
    if (sx > DBL_MAX / 100 || sy > DBL_MAX / 100)
    {
        return FVM_INVALID_ARGUMENT;
    }
    double radians = sx ? std::atan2(matrix.yx, matrix.xx) : sy ? std::atan2(-matrix.xy, matrix.yy) : 0;
    double cs = std::cos(radians), sn = std::sin(radians);
    double bx = sy ? (cs * matrix.xy + sn * matrix.yy) / sy : 0;
    double by = sy ? (-sn * matrix.xy + cs * matrix.yy) / sy : 1;
    FVM_Object *data = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    /* [GC:] Stage both maps before publishing, preserving all existing managed edges on failure. */
    fvm_detail::map<fvm_detail::string, FVM_Value> properties = o->properties;
    fvm_detail::map<fvm_detail::string, FVM_Value> private_state = data->properties;
    properties["_x"] = number(matrix.x0);
    properties["_y"] = number(matrix.y0);
    properties["_xscale"] = number(sx * 100);
    properties["_yscale"] = number(sy * 100);
    properties["_rotation"] = number(radians * FVM_MOVIECLIP_DEGREES_PER_HALF_TURN / std::acos(-1.0));
    private_state["basis_x"] = number(bx);
    private_state["basis_y"] = number(by);
    o->properties.swap(properties);
    data->properties.swap(private_state);
    return FVM_OK;
}


#include "movieclip_viewport_geometry.inc"


/* Compose a clip's local transform with every ancestor, rejecting cyclic parent chains. */
FVM_Result matrix(FVM_Context *c, FVM_Object *o, FVM_Affine &out)
{
    out = identity();
    unsigned int levels = 0;
    while (o && levels++ < FVM_MOVIECLIP_MATRIX_MAX_ANCESTORS)
    {
        FVM_Affine local;
        FVM_Result r = visual_matrix(c, o, local);
        if (r != FVM_OK)
        {
            return r;
        }
        out = multiply(local, out);
        o = parent(o);
    }
    return o ? FVM_INVALID_ARGUMENT : FVM_OK;
}


/* Compute and return invert. */
bool invert(FVM_Affine &m)
{
    double d = m.xx * m.yy - m.xy * m.yx;
    if (d == 0 || d != d)
    {
        return false;
    }
    FVM_Affine old = m;

    /* Computation / Вычисление и обновление состояния. */
    m.xx = old.yy / d;
    m.xy = -old.xy / d;
    m.yx = -old.yx / d;
    m.yy = old.xx / d;
    m.x0 = -(m.xx * old.x0 + m.xy * old.y0);
    m.y0 = -(m.yx * old.x0 + m.yy * old.y0);
    return true;
}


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
    data->properties["playing"] = number(enabled ? 1 : 0);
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
                data->properties["playing"] = number(play ? 1 : 0);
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
    data->properties["frame"] = number(desired);
    data->properties["playing"] = number(play ? 1 : 0);
    data->properties["entered"] = number(0);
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


/* Fill the current value. */
FVM_Result fill(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *data = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    double rgb = 0, alpha = 100;
    r = args(c, n, a, 0, 0, rgb);
    if (r != FVM_OK)
    {
        return r;
    }
    r = args(c, n, a, 1, 100, alpha);
    if (r != FVM_OK)
    {
        return r;
    }

    /* Computation / Вычисление и обновление состояния. */
    data->properties["fill"] = number(1);
    data->properties["rgb"] = number(packed_rgb(rgb));
    data->properties["alpha"] = number(alpha < 0 ? 0 : alpha > 100 ? 100 : alpha);
    data->properties["active"] = object(0);
    /* [GC:] Release the current ramp without altering gradients retained by older paths. */
    data->properties.erase("gradient");
    /* [GC:] Release only the current bitmap style; completed paths retain their own source. */
    data->properties.erase("bitmap");
    fvm_value_undefined(out);
    return FVM_OK;
}


/* Fill end. */
FVM_Result end_fill(FVM_Context *, FVM_Object *o, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *data = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }

    /* Computation / Вычисление и обновление состояния. */
    data->properties["fill"] = number(0);
    data->properties["active"] = object(0);
    /* [GC:] Release the current ramp without altering gradients retained by older paths. */
    data->properties.erase("gradient");
    /* [GC:] Release only the current bitmap style; completed paths retain their own source. */
    data->properties.erase("bitmap");
    fvm_value_undefined(out);
    return FVM_OK;
}


/* Compare a coerced script option by counted bytes, rejecting embedded-NUL suffixes. */
bool line_option(const FVM_Value &value, const char *literal)
{
    size_t length = std::strlen(literal);
    return value.type == FVM_VALUE_STRING && fvm_string_size(value) == length &&
           (!length || std::memcmp(value.string, literal, length) == 0);
}


/* Read an optional line scalar; explicit undefined retains the documented default. */
FVM_Result line_number(FVM_Context *c, unsigned n, const FVM_Value *a, unsigned index, double fallback, double &out)
{
    if (index >= n || a[index].type == FVM_VALUE_UNDEFINED)
    {
        out = fallback;
        return FVM_OK;
    }
    return args(c, n, a, index, fallback, out);
}


/* [GC:] Coerce supported SWF8 line options before publishing any new current style.
 * SWF1-7 ignore extra arguments without invoking their conversion callbacks. */
FVM_Result line_options(FVM_Context *c, unsigned n, const FVM_Value *a,
    unsigned &cap, unsigned &join, double &miter_limit, unsigned &scale_mode, bool &pixel_hinting)
{
    if (c->swf_loaded && c->swf_info.version < FVM_LINE_STYLE_EXTRA_MIN_VERSION)
    {
        return FVM_OK;
    }
    if (n > FVM_LINE_STYLE_HINTING && a[FVM_LINE_STYLE_HINTING].type != FVM_VALUE_UNDEFINED)
    {
        FVM_Value hint;
        FVM_Result r = fvm_exec_to_boolean(c, a + FVM_LINE_STYLE_HINTING, &hint);
        if (r != FVM_OK)
        {
            return r;
        }
        pixel_hinting = hint.boolean != 0;
    }
    const unsigned indices[] = {FVM_LINE_STYLE_SCALE, FVM_LINE_STYLE_CAP, FVM_LINE_STYLE_JOIN};
    for (unsigned i = 0; i < sizeof(indices) / sizeof(indices[0]); ++i)
    {
        unsigned index = indices[i];
        if (n <= index || a[index].type == FVM_VALUE_UNDEFINED)
        {
            continue;
        }
        FVM_Value option;
        FVM_Result r = fvm_value_to_string(c, a + index, &option);
        if (r != FVM_OK)
        {
            return r;
        }
        if (index == FVM_LINE_STYLE_SCALE)
        {
            if (line_option(option, "none"))
            {
                scale_mode = FVM_STROKE_SCALE_NONE;
            }
            else if (line_option(option, "horizontal"))
            {
                scale_mode = FVM_STROKE_NO_HORIZONTAL_SCALE;
            }
            else if (line_option(option, "vertical"))
            {
                scale_mode = FVM_STROKE_NO_VERTICAL_SCALE;
            }
            else if (!line_option(option, "normal"))
            {
                return FVM_UNSUPPORTED;
            }
        }
        else if (index == FVM_LINE_STYLE_CAP)
        {
            if (line_option(option, "none"))
            {
                cap = FVM_STROKE_CAP_BUTT;
            }
            else if (line_option(option, "square"))
            {
                cap = FVM_STROKE_CAP_SQUARE;
            }
            else if (!line_option(option, "round"))
            {
                return FVM_UNSUPPORTED;
            }
        }
        else
        {
            if (line_option(option, "bevel"))
            {
                join = FVM_STROKE_JOIN_BEVEL;
            }
            else if (line_option(option, "miter"))
            {
                join = FVM_STROKE_JOIN_MITER;
                r = line_number(c, n, a, FVM_LINE_STYLE_MITER_LIMIT, FVM_STROKE_MITER_DEFAULT_LIMIT, miter_limit);
                if (r != FVM_OK)
                {
                    return r;
                }
                miter_limit = miter_limit < FVM_STROKE_MITER_MIN_LIMIT ? FVM_STROKE_MITER_MIN_LIMIT :
                    miter_limit > FVM_LINE_STYLE_MAX_MITER ? FVM_LINE_STYLE_MAX_MITER : miter_limit;
            }
            else if (!line_option(option, "round"))
            {
                return FVM_UNSUPPORTED;
            }
        }
    }
    return FVM_OK;
}


/* [GC:] Stage current line scalars and optional selectors, then publish with one map swap.
 * Completed paths retain their previous paint and descriptor edges on every outcome. */
FVM_Result line_style(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)
{
    FVM_Object *data = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    bool enabled = n && a[FVM_LINE_STYLE_WIDTH].type != FVM_VALUE_UNDEFINED;
    double width = 0, rgb = 0, alpha = 100;
    unsigned cap = FVM_STROKE_CAP_ROUND, join = FVM_STROKE_JOIN_ROUND;
    unsigned scale_mode = FVM_STROKE_SCALE_NORMAL;
    bool pixel_hinting = false;
    double miter_limit = FVM_STROKE_MITER_DEFAULT_LIMIT;
    if (enabled)
    {
        r = line_number(c, n, a, FVM_LINE_STYLE_WIDTH, 0, width);
        if (r == FVM_OK)
        {
            r = line_number(c, n, a, FVM_LINE_STYLE_RGB, 0, rgb);
        }
        if (r == FVM_OK)
        {
            r = line_number(c, n, a, FVM_LINE_STYLE_ALPHA, 100, alpha);
        }
        if (r == FVM_OK)
        {
            r = line_options(c, n, a, cap, join, miter_limit, scale_mode, pixel_hinting);
        }
        if (r != FVM_OK)
        {
            return r;
        }
    }
    /* [GC:] Coercion side effects have completed; retain their latest state in the staged map.
     * All following allocations precede the swap, so OOM cannot partially replace a style. */
    Properties staged = data->properties;
    staged["stroke"] = number(enabled ? 1 : 0);
    staged["width"] = number(width < 0 ? 0 : width > FVM_LINE_STYLE_MAX_WIDTH ? FVM_LINE_STYLE_MAX_WIDTH : width);
    staged["lineRgb"] = number(packed_rgb(rgb));
    staged["lineAlpha"] = number(alpha < 0 ? 0 : alpha > 100 ? 100 : alpha);
    staged.erase("lineCap");
    staged.erase("lineJoin");
    staged.erase("lineMiterLimit");
    staged.erase("lineScaleMode");
    staged.erase("linePixelHinting");
    if (cap)
    {
        staged["lineCap"] = number(cap);
    }
    if (join)
    {
        staged["lineJoin"] = number(join);
    }
    if (join == FVM_STROKE_JOIN_MITER)
    {
        staged["lineMiterLimit"] = number(miter_limit);
    }
    if (scale_mode != FVM_STROKE_SCALE_NORMAL)
    {
        staged["lineScaleMode"] = number(scale_mode);
    }
    if (pixel_hinting)
    {
        staged["linePixelHinting"] = number(1);
    }
    /* [GC:] Release the current gradient only; previous paths retain their own ramp. */
    staged.erase("lineGradient");
    staged["active"] = object(0);
    data->properties.swap(staged);
    fvm_value_undefined(out);
    return FVM_OK;
}


/* Compute and return drawing. */
FVM_Result drawing(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *out, int verb)
{
    unsigned int count = verb == FVM_PATH_CUBIC ? 6 : verb == FVM_PATH_QUADRATIC ? 4 : 2;
    if (n < count)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *data = 0, *paths = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    r = private_object(data, "paths", paths);
    if (r != FVM_OK)
    {
        return r;
    }
    double values[6] = {0, 0, 0, 0, 0, 0};
    for (unsigned int i = 0; i < count; ++i)
    {
        r = args(c, n, a, i, 0, values[i]);
        if (r != FVM_OK || std::fabs(values[i]) > FVM_MOVIECLIP_MAX_DRAW_COORDINATE)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    /* [GC:] Find the publication slots after coercion. Their addresses stay
     * stable, so publishing a new path and advancing the pen cannot allocate.
     * Найти ячейки после приведения аргументов. Запись пути и пера не выделяет память. */
    Properties::iterator active = data->properties.find("active");
    Properties::iterator cursor_x = data->properties.find("cx");
    Properties::iterator cursor_y = data->properties.find("cy");
    if (active == data->properties.end() || cursor_x == data->properties.end() || cursor_y == data->properties.end())
    {
        return FVM_INVALID_ARGUMENT;
    }
    const bool continuing = active->second.type == FVM_VALUE_OBJECT;
    FVM_Object *part = continuing ? active->second.object : 0;
    FVM_Object *commands = 0;
    if (!part)
    {
        r = fvm_object_create(c, &part);
        if (r != FVM_OK)
        {
            return r;
        }
        r = fvm_object_create(c, &commands);
        if (r != FVM_OK)
        {
            return r;
        }
        part->properties["commands"] = object(commands);
        if (data->properties.find("gradient") != data->properties.end())
        { /* [GC:] A completed path retains the immutable ramp chosen when it begins. */
            part->properties["gradient"] = data->properties["gradient"];
        }
        if (data->properties.find("bitmap") != data->properties.end())
        { /* [GC:] This path retains the live bitmap and copied matrix chosen when it begins. */
            part->properties["bitmap"] = data->properties["bitmap"];
        }
        if (data->properties.find("lineGradient") != data->properties.end())
        { /* [GC:] Keep this path's stroke ramp independent of later style changes. */
            part->properties["lineGradient"] = data->properties["lineGradient"];
        }
        /* Optional selectors preserve legacy round graphs while retaining each new path's style. */
        const char *selectors[] = {"lineCap", "lineJoin", "lineMiterLimit", "lineScaleMode", "linePixelHinting"};
        for (unsigned i = 0; i < sizeof(selectors) / sizeof(selectors[0]); ++i)
        {
            Properties::iterator selected = data->properties.find(selectors[i]);
            if (selected != data->properties.end())
            {
                part->properties[selectors[i]] = selected->second;
            }
        }
        const char *style[] = {"fill", "rgb", "alpha", "stroke", "width", "lineRgb", "lineAlpha"};
        for (unsigned int i = 0; i < 7; ++i)
        {
            FVM_Value v;
            if (field(data, style[i], v) != FVM_OK)
            {
                return FVM_INVALID_ARGUMENT;
            }
            part->properties[style[i]] = v;
        }
        if (verb != FVM_PATH_MOVE)
        {
            FVM_Object *start = 0;
            r = fvm_object_create(c, &start);
            if (r != FVM_OK)
            {
                return r;
            }
            start->properties["verb"] = number(FVM_PATH_MOVE);
            start->properties["x0"] = cursor_x->second;
            start->properties["y0"] = cursor_y->second;
            commands->indexed[0] = object(start);
        }
    }
    else
    {
        r = private_object(part, "commands", commands);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    if (commands->indexed.size() >= FVM_MOVIECLIP_MAX_DRAW_COMMANDS ||
        paths->indexed.size() >= FVM_MOVIECLIP_MAX_DRAW_PATHS)
    {
        return FVM_OUT_OF_MEMORY;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *command = 0;
    r = fvm_object_create(c, &command);
    if (r != FVM_OK)
    {
        return r;
    }

    /* Computation / Вычисление и обновление состояния. */
    command->properties["verb"] = number(verb);
    command->properties["x0"] = number(values[0]);
    command->properties["y0"] = number(values[1]);
    if (count >= 4)
    {
        command->properties["x1"] = number(values[2]);
        command->properties["y1"] = number(values[3]);
    }
    if (count == 6)
    {
        command->properties["x2"] = number(values[4]);
        command->properties["y2"] = number(values[5]);
    }
    // EN: Insert one slot after validation. The map leaves its old state on allocation failure.
    // RU: Вставить одну позицию после проверки. При ошибке выделения таблица сохраняет состояние.
    commands->indexed[(unsigned long)commands->indexed.size()] = object(command);
    if (!continuing)
    {
        paths->indexed[(unsigned long)paths->indexed.size()] = object(part);
        active->second = object(part);
    }

    /* Computation / Вычисление и обновление состояния. */
    cursor_x->second = number(values[count - 2]);
    cursor_y->second = number(values[count - 1]);
    fvm_value_undefined(out);
    return FVM_OK;
}


/* Compute and return move to. */
FVM_Result move_to(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *v, void *)
{
    return drawing(c, o, n, a, v, FVM_PATH_MOVE);
}


/* Compute and return line to. */
FVM_Result line_to(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *v, void *)
{
    return drawing(c, o, n, a, v, FVM_PATH_LINE);
}


/* Compute and return curve to. */
FVM_Result curve_to(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *v, void *)
{
    return drawing(c, o, n, a, v, FVM_PATH_QUADRATIC);
}


/* EN: Append two cubic controls and an endpoint to this clip's retained path.
 * RU: Добавить две кубические управляющие точки и конец в контур клипа. */
FVM_Result cubic_curve_to(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *v, void *)
{
    return drawing(c, o, n, a, v, FVM_PATH_CUBIC);
}


/* Clear the current value. */
FVM_Result clear(FVM_Context *, FVM_Object *o, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *data = 0, *paths = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    r = private_object(data, "paths", paths);
    if (r != FVM_OK)
    {
        return r;
    }

    /* Computation / Вычисление и обновление состояния. */
    paths->indexed.clear();
    data->properties["active"] = object(0);
    data->properties["cx"] = number(0);
    data->properties["cy"] = number(0);
    data->properties["fill"] = number(0);
    data->properties["stroke"] = number(0);
    data->properties["width"] = number(0);
    data->properties["rgb"] = data->properties["lineRgb"] = number(0);
    data->properties["alpha"] = data->properties["lineAlpha"] = number(100);
    /* [GC:] Clearing graphics releases the active/current ramp after dropping all path edges. */
    data->properties.erase("gradient");
    /* [GC:] Clearing disables strokes and releases their current descriptor as well. */
    data->properties.erase("lineGradient");
    data->properties.erase("lineCap");
    data->properties.erase("lineJoin");
    data->properties.erase("lineMiterLimit");
    data->properties.erase("lineScaleMode");
    data->properties.erase("linePixelHinting");
    /* [GC:] Release only the current bitmap style; completed paths retain their own source. */
    data->properties.erase("bitmap");
    fvm_value_undefined(out);
    return FVM_OK;
}


/* Compute and return path. */
FVM_Result path(FVM_Context *c, FVM_Object *part, const FVM_Affine &matrix, FVM_Path **out)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *commands = 0;
    FVM_Result r = private_object(part, "commands", commands);
    if (r != FVM_OK)
    {
        return r;
    }
    r = fvm_path_create(out);
    if (r != FVM_OK)
    {
        return r;
    }


    /* Define Guard struct and its representation. */
    struct Guard
    {
        FVM_Path **path;
        bool active;


        /* Initialize Guard and its owned state. */
        explicit Guard(FVM_Path **p) : path(p), active(true)
        {
        }


        /* Release the resources owned by this Guard instance. */
        ~Guard()
        {
            if (active && *path)
            {
                fvm_path_destroy(*path);
                *path = 0;
            }
        }
    } guard(out);

    for (unsigned long i = 0; i < commands->indexed.size(); ++i)
    {
        Slots::iterator entry = commands->indexed.find(i);
        if (entry == commands->indexed.end() || entry->second.type != FVM_VALUE_OBJECT)
        {
            fvm_path_destroy(*out);
            *out = 0;
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Object *data = entry->second.object;
        unsigned long verb = 0;
        r = integer_field(data, "verb", FVM_PATH_CLOSE, verb);
        if (r != FVM_OK)
        {
            fvm_path_destroy(*out);
            *out = 0;
            return FVM_INVALID_ARGUMENT;
        }
        FVM_PathCommand cmd;
        std::memset(&cmd, 0, sizeof(cmd));
        cmd.verb = (FVM_PathVerb)verb;
        r = numeric(c, data, "x0", cmd.x[0]);
        if (r == FVM_OK)
        {
            r = numeric(c, data, "y0", cmd.y[0]);
        }
        if (r == FVM_OK && (verb == FVM_PATH_QUADRATIC || verb == FVM_PATH_CUBIC))
        {
            r = numeric(c, data, "x1", cmd.x[1]);
            if (r == FVM_OK)
            {
                r = numeric(c, data, "y1", cmd.y[1]);
            }
        }
        if (r == FVM_OK && verb == FVM_PATH_CUBIC)
        {
            r = numeric(c, data, "x2", cmd.x[2]);
            if (r == FVM_OK)
            {
                r = numeric(c, data, "y2", cmd.y[2]);
            }
        }
        if (r == FVM_OK)
        {
            r = fvm_path_add(*out, &cmd);
        }
        if (r != FVM_OK)
        {
            fvm_path_destroy(*out);
            *out = 0;
            return r;
        }
    }
    r = fvm_path_transform(*out, &matrix);
    if (r != FVM_OK)
    {
        fvm_path_destroy(*out);
        *out = 0;
    }
    if (r == FVM_OK)
    {
        guard.active = false;
    }
    return r;
}


/* EN: Restore own stroke scalars from part. Missing end cap inherits the start.
 * RU: Прочитать числовые параметры штриха из part. Отсутствующий конец наследует начало. */
FVM_Result stroke_selectors(FVM_Object *part, FVM_StrokeCaps &cap, unsigned &join, double &miter_limit,
    unsigned &scale_mode, unsigned &pixel_hinting)
{
    const char *style_names[] = {"lineCap", "lineEndCap", "lineJoin", "lineScaleMode", "linePixelHinting"};
    unsigned *style_values[] = {&cap.start, &cap.end, &join, &scale_mode, &pixel_hinting};
    const unsigned style_limits[] = {FVM_STROKE_CAP_SQUARE, FVM_STROKE_CAP_SQUARE, FVM_STROKE_JOIN_MITER,
        FVM_STROKE_SCALE_NONE, 1};
    for (unsigned style = 0; style < sizeof(style_values) / sizeof(style_values[0]); ++style)
    {
        Properties::iterator entry = part->properties.find(style_names[style]);
        if (entry == part->properties.end())
        {
            if (style_values[style] == &cap.end)
            {
                cap.end = cap.start;
            }
            continue;
        }
        const FVM_Value &value = entry->second;
        if (value.type != FVM_VALUE_NUMBER || !(value.number >= 0 && value.number <= style_limits[style]) ||
            value.number != std::floor(value.number))
        {
            return FVM_INVALID_ARGUMENT;
        }
        *style_values[style] = (unsigned)value.number;
    }
    if (join == FVM_STROKE_JOIN_MITER)
    {
        const Properties::const_iterator entry = part->properties.find("lineMiterLimit");
        if (entry != part->properties.end())
        {
            const FVM_Value &value = entry->second;
            if (value.type != FVM_VALUE_NUMBER || !(value.number >= FVM_STROKE_MITER_MIN_LIMIT &&
                value.number <= FVM_STROKE_MITER_MAX_LIMIT))
            {
                return FVM_INVALID_ARGUMENT;
            }
            miter_limit = value.number;
        }
    }
    return FVM_OK;
}

#include "stroke_hint.inc"

/* EN: Extend an existing envelope or initialize it from the first contributing shape.
 * RU: Расширить границы или инициализировать их по первой фигуре. */
void include_bounds(FVM_PathBounds &out, bool &any, const FVM_PathBounds &part)
{
    if (!any)
    {
        out = part;
        any = true;
        return;
    }
    if (part.x_min < out.x_min)
    {
        out.x_min = part.x_min;
    }
    if (part.y_min < out.y_min)
    {
        out.y_min = part.y_min;
    }
    if (part.x_max > out.x_max)
    {
        out.x_max = part.x_max;
    }
    if (part.y_max > out.y_max)
    {
        out.y_max = part.y_max;
    }
}


/* EN: Project all four corners of an authored axis-aligned envelope.
 * RU: Преобразовать четыре угла авторского прямоугольника. */
FVM_PathBounds project_box(const FVM_PathBounds &box, const FVM_Affine &matrix)
{
    const FVM_PathBounds projected = {
        matrix.x0 + matrix.xx * (matrix.xx < 0 ? box.x_max : box.x_min) +
            matrix.xy * (matrix.xy < 0 ? box.y_max : box.y_min),
        matrix.y0 + matrix.yx * (matrix.yx < 0 ? box.x_max : box.x_min) +
            matrix.yy * (matrix.yy < 0 ? box.y_max : box.y_min),
        matrix.x0 + matrix.xx * (matrix.xx < 0 ? box.x_min : box.x_max) +
            matrix.xy * (matrix.xy < 0 ? box.y_min : box.y_max),
        matrix.y0 + matrix.yx * (matrix.yx < 0 ? box.x_min : box.x_max) +
            matrix.yy * (matrix.yy < 0 ? box.y_min : box.y_max)};
    return projected;
}


/* Collect stable geometry snapshots in world space or an accumulated parent-space transform.
 * SWF 8 script queries can keep one local envelope per clip before projecting it. */
FVM_Result bounds(FVM_Context *c,
                  FVM_Object *o,
                  const FVM_Affine &target,
                  bool stroke,
                  FVM_PathBounds &out,
                  bool &any,
                  unsigned int depth,
                  bool parent_space = false,
                  bool transform_self = true,
                  bool authored_box = false)
{
    if (depth > FVM_MOVIECLIP_GEOMETRY_MAX_DEPTH)
    {
        return FVM_INVALID_ARGUMENT;
    }


    /* [GC:] Matrix/style callbacks cannot collect detached nodes retained by native snapshots. */
    FVM_NativeCallGuard native(c);
    FVM_Object *data = 0, *paths = 0, *children = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    r = private_object(data, "paths", paths);
    if (r != FVM_OK)
    {
        return r;
    }
    r = private_object(data, "children", children);
    if (r != FVM_OK)
    {
        return r;
    }
    /* Capture traversal order before replaceable transform getters can mutate the display list. */
    Slots path_snapshot = paths->indexed;
    Slots child_snapshot = children->indexed;
    FVM_Affine world;
    if (transform_self)
    {
        r = parent_space ? visual_matrix(c, o, world) : matrix(c, o, world);
    }
    else
    {
        world = identity();
    }
    if (r != FVM_OK)
    {
        return r;
    }
    world = multiply(target, world);
    double scroll[4];
    if (fvm_movieclip_viewport::rectangle(*data, scroll))
    {
        if (scroll[2] > 0 && scroll[3] > 0)
        {
            const FVM_PathBounds box = {scroll[0], scroll[1], scroll[0] + scroll[2], scroll[1] + scroll[3]};
            include_bounds(out, any, project_box(box, world));
        }
        return FVM_OK;
    }

    /* EN: An axis-aligned nonuniform transform projects the authored envelope.
     * RU: При неравномерном масштабе по осям преобразуются авторские границы. */
    const bool project_authored = !authored_box && stroke && !world.xy && !world.yx && world.xx && world.yy &&
        std::fabs(world.xx) != std::fabs(world.yy);
    FVM_PathBounds local;
    bool populated = false;
    FVM_PathBounds &destination = authored_box ? local : out;
    bool &present = authored_box ? populated : any;
    if (data->properties.find("avm2_video_bounds") != data->properties.end())
    {
        FVM_Object *symbol = 0;
        unsigned long width = 0, height = 0;
        if (private_object(data, "scene_symbol", symbol) == FVM_OK &&
            integer_field(symbol, "video_width", FVM_VIDEO_MAX_EXTENT, width) == FVM_OK &&
            integer_field(symbol, "video_height", FVM_VIDEO_MAX_EXTENT, height) == FVM_OK)
        {
            const FVM_PathBounds video = {0, 0, static_cast<double>(width), static_cast<double>(height)};
            include_bounds(destination, present, authored_box ? video : project_box(video, world));
        }
    }
    for (Slots::iterator i = path_snapshot.begin(); i != path_snapshot.end(); ++i)
    {
        if (i->second.type != FVM_VALUE_OBJECT)
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Path *p = 0;
        bool project_bounds = project_authored;
        r = path(c, i->second.object, authored_box || project_bounds ? identity() : world, &p);
        if (r != FVM_OK)
        {
            return r;
        }


        OwnedPath ownership(p);
        FVM_PathBounds b;
        r = fvm_path_bounds(p, &b);
        size_t count = fvm_path_count(p);
        if (r != FVM_OK)
        {
            return r;
        }
        if (!count)
        {
            continue;
        }
        FVM_Value line;
        if (stroke && field(i->second.object, "stroke", line) == FVM_OK && line.number)
        {
            double width = 0;
            r = numeric(c, i->second.object, "width", width);
            if (r != FVM_OK)
            {
                return r;
            }
            if (authored_box && !width)
            {
                include_bounds(destination, present, b); /* Flash measures the authored centerline of a hairline. */
                continue;
            }
            if (project_bounds && !width)
            {
                /* EN: Hairlines still use the one-pixel envelope in the target space.
                 * RU: Тонкая линия сохраняет границы в один пиксель целевых координат. */
                r = fvm_path_transform(p, &world);
                if (r == FVM_OK)
                {
                    r = fvm_path_bounds(p, &b);
                }
                if (r != FVM_OK)
                {
                    return r;
                }
                project_bounds = false;
            }
            FVM_StrokeCaps cap;
            unsigned join = FVM_STROKE_JOIN_ROUND;
            double miter_limit = FVM_STROKE_MITER_DEFAULT_LIMIT;
            unsigned scale_mode = FVM_STROKE_SCALE_NORMAL;
            unsigned pixel_hinting = 0;
            r = stroke_selectors(i->second.object, cap, join, miter_limit, scale_mode, pixel_hinting);
            if (r != FVM_OK)
            {
                return r;
            }
            double scale = 1;
            if (!authored_box && !project_bounds && width)
            {
                const double x_scale = vector_length(world.xx, world.yx);
                const double y_scale = vector_length(world.xy, world.yy);
                scale = x_scale > y_scale ? x_scale : y_scale;
            }
            const double effective = width ? width * scale : 1;
            FVM_PathBounds selected_bounds;
            int has_segments = 0;
            {
                if (!(width >= 0 && effective >= 0))
                {
                    return FVM_INVALID_ARGUMENT;
                }
                if (effective > 0)
                {
                    r = fvm_path_stroke_bounds_style(p, effective, cap, join, &selected_bounds, &has_segments, miter_limit);
                }
                else
                {
                    std::memset(&selected_bounds, 0, sizeof(selected_bounds));
                    r = FVM_OK;
                }
                if (r != FVM_OK && r != FVM_UNSUPPORTED)
                {
                    return r;
                }
            }
            if (r == FVM_OK)
            {
                FVM_Value fill;
                bool filled = field(i->second.object, "fill", fill) == FVM_OK && fill.number;
                if (!has_segments && !filled)
                {
                    continue;
                }
                if (!filled)
                {
                    b = selected_bounds;
                }
                else if (has_segments)
                {
                    if (selected_bounds.x_min < b.x_min)
                    {
                        b.x_min = selected_bounds.x_min;
                    }
                    if (selected_bounds.y_min < b.y_min)
                    {
                        b.y_min = selected_bounds.y_min;
                    }
                    if (selected_bounds.x_max > b.x_max)
                    {
                        b.x_max = selected_bounds.x_max;
                    }
                    if (selected_bounds.y_max > b.y_max)
                    {
                        b.y_max = selected_bounds.y_max;
                    }
                }
            }
            else
            {
                /* Curves retain a conservative envelope for both caps and miters. */
                const double radius = effective / 2 * fvm_stroke_extent_factor(cap, join, miter_limit);
                b.x_min -= radius;
                b.y_min -= radius;
                b.x_max += radius;
                b.y_max += radius;
                r = FVM_OK;
            }
        }
        if (project_bounds)
        {
            b = project_box(b, world);
        }
        include_bounds(destination, present, b);
    }
    for (Slots::iterator i = child_snapshot.begin(); i != child_snapshot.end(); ++i)
    {
        if (i->second.type != FVM_VALUE_OBJECT)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const FVM_Affine child_space = parent_space ? world : target;
        r = bounds(c, i->second.object, authored_box ? identity() : child_space,
            stroke, destination, present, depth + 1, parent_space || authored_box, true, authored_box);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    if (authored_box && populated)
    {
        include_bounds(out, any, project_box(local, world));
    }
    return FVM_OK;
}


/* Undefined dimension ratios propagate to the final zero-scale fallback without dividing by zero. */
double dimension_ratio(double numerator, double denominator)
{
    return denominator != 0 ? numerator / denominator : std::numeric_limits<double>::quiet_NaN();
}


/* Resize one indexed dimension using untransformed vector bounds and the pinned rotated-scale rule. */
FVM_Result resize_dimension(FVM_Context *c, FVM_Object *clip, bool width, double requested)
{


    /* [GC:] Retain geometry snapshots and staged property edges across descendant transform getters. */
    FVM_NativeCallGuard guard(c);
    FVM_PathBounds extent;
    std::memset(&extent, 0, sizeof(extent));
    bool any = false;
    FVM_Result status = bounds(c, clip, identity(), true, extent, any, 0, true, false);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_Value x, y, rotation;
    if (field(clip, "_xscale", x) != FVM_OK || field(clip, "_yscale", y) != FVM_OK ||
        field(clip, "_rotation", rotation) != FVM_OK || x.type != FVM_VALUE_NUMBER || y.type != FVM_VALUE_NUMBER ||
        rotation.type != FVM_VALUE_NUMBER)
    {
        return FVM_INVALID_ARGUMENT;
    }
    double primary = width ? extent.x_max - extent.x_min : extent.y_max - extent.y_min;
    double other = width ? extent.y_max - extent.y_min : extent.x_max - extent.x_min;
    double aspect = dimension_ratio(other, primary);
    double target = primary != 0 ? dimension_ratio(requested, primary) : 0;
    double target_other = primary != 0 ? dimension_ratio(requested, other) : 0;
    double old_primary = (width ? x.number : y.number) / FVM_MOVIECLIP_DIMENSION_PERCENT;
    double old_other = (width ? y.number : x.number) / FVM_MOVIECLIP_DIMENSION_PERCENT;
    double radians = std::fmod(rotation.number, FVM_MOVIECLIP_DEGREES_PER_TURN) * std::acos(-1.0) /
                     FVM_MOVIECLIP_DEGREES_PER_HALF_TURN;
    double cs = std::fabs(std::cos(radians)), sn = std::fabs(std::sin(radians));
    double denominator = aspect * cs + sn;
    double changed = dimension_ratio(aspect * (cs * target + sn * target_other), (cs + aspect * sn) * denominator);
    double retained = dimension_ratio(sn * old_primary + aspect * cs * old_other, denominator);
    if (changed != changed || std::fabs(changed) > DBL_MAX)
    {
        changed = 0;
    }
    if (retained != retained || std::fabs(retained) > DBL_MAX)
    {
        retained = 0;
    }
    if (std::fabs(changed) > DBL_MAX / FVM_MOVIECLIP_DIMENSION_PERCENT ||
        std::fabs(retained) > DBL_MAX / FVM_MOVIECLIP_DIMENSION_PERCENT)
    {
        return FVM_UNSUPPORTED;
    }
    /* [GC:] Publish both intrinsic scales together; OOM leaves the pre-publication state intact. */
    Properties staged = clip->properties;
    staged["_xscale"] = number((width ? changed : retained) * FVM_MOVIECLIP_DIMENSION_PERCENT);
    staged["_yscale"] = number((width ? retained : changed) * FVM_MOVIECLIP_DIMENSION_PERCENT);
    clip->properties.swap(staged);
    return FVM_OK;
}


/* Read bounds. */
FVM_Result get_bounds(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *out, bool stroke)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Affine coordinate = identity();
    FVM_Object *const space = n && a[0].type == FVM_VALUE_OBJECT ? a[0].object : o;
    const bool authored_box = c->swf_loaded && c->swf_info.version >= FVM_SWF_VERSION_8;
    const bool local = authored_box && space == o;
    if (!local)
    {
        const FVM_Result r = matrix(c, space, coordinate);
        if (r != FVM_OK)
        {
            return r;
        }
        if (!invert(coordinate))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    FVM_PathBounds b;
    std::memset(&b, 0, sizeof(b));
    bool any = false;
    FVM_Result r = bounds(c, o, coordinate, stroke, b, any, 0, false, !local, authored_box);
    if (r != FVM_OK)
    {
        return r;
    }
    if (authored_box && any && !local)
    {
        double *const edges[] = {&b.x_min, &b.y_min, &b.x_max, &b.y_max};
        const double finite = std::numeric_limits<double>::max() / FVM_MOVIECLIP_TWIPS_PER_PIXEL;
        for (size_t edge = 0; edge < sizeof(edges) / sizeof(edges[0]); ++edge)
        {
            const double value = *edges[edge];
            if (!(value >= -finite && value <= finite))
            {
                return FVM_INVALID_ARGUMENT;
            }
            *edges[edge] = std::floor(value * FVM_MOVIECLIP_TWIPS_PER_PIXEL + 0.5) / FVM_MOVIECLIP_TWIPS_PER_PIXEL;
        }
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *result = 0;
    r = fvm_object_create(c, &result);
    if (r != FVM_OK)
    {
        return r;
    }

    /* Computation / Вычисление и обновление состояния. */
    result->properties["xMin"] = number(b.x_min);
    result->properties["yMin"] = number(b.y_min);
    result->properties["xMax"] = number(b.x_max);
    result->properties["yMax"] = number(b.y_max);
    *out = object(result);
    return FVM_OK;
}


/* Compute and return bounds method. */
FVM_Result bounds_method(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *v, void *)
{
    return get_bounds(c, o, n, a, v, true);
}


/* Compute and return rect method. */
FVM_Result rect_method(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *v, void *)
{
    return get_bounds(c, o, n, a, v, false);
}


/* [GC:] EN: Test paint at a world point under the caller's barrier. own_only clips
 * the test to o's paint. silhouette ignores strokes. masked and sibling_masks
 * apply the stored masks to descendants. depth bounds recursion and yes records a hit.
 * RU: Проверить контуры в мировой точке под барьером. own_only ограничивает
 * проверку контурами o. silhouette исключает обводку. masked и sibling_masks
 * применяют маски к потомкам. depth ограничивает обход, yes отмечает попадание. */
FVM_Result shape_hit(FVM_Context *c, FVM_Object *o, double x, double y, bool &yes, unsigned depth,
    bool silhouette = false, bool masked = false, bool sibling_masks = false, bool own_only = false)
{
    if (depth > FVM_MOVIECLIP_GEOMETRY_MAX_DEPTH)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *data = 0, *paths = 0, *children = 0;
    FVM_Result r = state(o, data);
    if (r == FVM_OK)
    {
        r = private_object(data, "paths", paths);
    }
    if (r == FVM_OK && !own_only)
    {
        r = private_object(data, "children", children);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    if (own_only && paths->indexed.empty())
    {
        return FVM_OK;
    }
    if (masked && depth)
    {
        bool allowed = false;
        r = sibling_masks ? fvm_movieclip_point_in_masks(c, o, x, y, allowed) :
            fvm_movieclip_script_mask_hit(c, o, x, y, allowed);
        if (r != FVM_OK || !allowed)
        {
            return r;
        }
    }
    if (silhouette && depth)
    {
        double visible = 0;
        r = numeric(c, o, "_visible", visible);
        if (r != FVM_OK || !visible)
        {
            return r;
        }
    }
    bool visible = false;
    r = fvm_movieclip_viewport_hit(c, o, data, x, y, visible);
    if (r != FVM_OK || !visible)
    {
        return r;
    }
    r = fvm_movieclip_grid_point(c, o, x, y);
    if (r != FVM_OK)
    {
        return r;
    }
    /* [GC:] Native barriers protect the copied geometry edges even if display getters mutate them.
     */
    Slots paints = paths->indexed;
    Slots descendants;
    if (children)
    {
        descendants = children->indexed;
    }
    FVM_Affine world;
    r = matrix(c, o, world);
    if (r != FVM_OK)
    {
        return r;
    }
    for (Slots::iterator i = paints.begin(); i != paints.end(); ++i)
    {
        if (i->second.type != FVM_VALUE_OBJECT)
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Object *paint = i->second.object;
        double fill = 0, stroke = 0, width = 0;
        r = numeric(c, paint, "fill", fill);
        if (r == FVM_OK)
        {
            r = numeric(c, paint, "stroke", stroke);
        }
        if (r != FVM_OK)
        {
            return r;
        }
        if (!fill && !stroke)
        {
            continue;
        }
        FVM_Path *geometry = 0;
        r = path(c, paint, world, &geometry);
        if (r != FVM_OK)
        {
            return r;
        }


        OwnedPath ownership(geometry);
        int hit = 0;
        FVM_Value rule;
        int even_odd = field(paint, "even_odd", rule) == FVM_OK && rule.number ? 1 : 0;
        if (fill)
        {
            r = fvm_path_hit_test(geometry, x, y, 0, even_odd, &hit);
        }
        if (r == FVM_OK && !hit && stroke && !silhouette)
        {
            r = numeric(c, paint, "width", width);
            FVM_StrokeCaps cap;
            unsigned join = FVM_STROKE_JOIN_ROUND;
            double miter_limit = FVM_STROKE_MITER_DEFAULT_LIMIT;
            unsigned scale_mode = FVM_STROKE_SCALE_NORMAL;
            unsigned pixel_hinting = 0;
            if (r == FVM_OK)
            {
                r = stroke_selectors(paint, cap, join, miter_limit, scale_mode, pixel_hinting);
            }
            if (r == FVM_OK)
            {
                double effective = stroke_width(width, world, scale_mode);
                if (width < 0)
                {
                    return FVM_INVALID_ARGUMENT;
                }
                if (pixel_hinting && effective > 0)
                {
                    r = hint_stroke(geometry, effective);
                }
                if (r == FVM_OK && effective > 0)
                {
                    r = fvm_path_hit_test_style(geometry, x, y, effective, even_odd, &hit, cap, join, miter_limit);
                }
            }
        }
        if (r != FVM_OK)
        {
            return r;
        }
        if (hit)
        {
            yes = true;
            return FVM_OK;
        }
    }
    bool authored_masks = false;
    if (masked)
    {
        for (Slots::const_iterator i = descendants.begin(); i != descendants.end(); ++i)
        {
            FVM_Object *child_data = 0;
            if (i->second.type == FVM_VALUE_OBJECT && state(i->second.object, child_data) == FVM_OK &&
                child_data->properties.find("clip_depth") != child_data->properties.end())
            {
                authored_masks = true;
                break;
            }
        }
    }
    for (Slots::iterator i = descendants.begin(); i != descendants.end(); ++i)
    {
        if (i->second.type != FVM_VALUE_OBJECT)
        {
            return FVM_INVALID_ARGUMENT;
        }
        r = shape_hit(c, i->second.object, x, y, yes, depth + 1, silhouette, masked, authored_masks);
        if (r != FVM_OK || yes)
        {
            return r;
        }
    }
    return FVM_OK;
}


/* Apply ActionScript truthiness to the optional shape flag without invoking user code. */
bool shape_flag(const FVM_Value &value)
{
    if (value.type == FVM_VALUE_BOOLEAN)
    {
        return value.boolean != 0;
    }
    if (value.type == FVM_VALUE_NUMBER)
    {
        return value.number != 0 && value.number == value.number;
    }
    if (value.type == FVM_VALUE_STRING)
    {
        return fvm_string_size(value) != 0;
    }
    return value.type == FVM_VALUE_OBJECT;
}


/* Test native geometry; loaded point coordinates belong to the unlocked root space. */
FVM_Result hit(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)
{
    FVM_PathBounds b;
    std::memset(&b, 0, sizeof(b));

    /* Initialization / Инициализация локального состояния. */
    bool any = false;
    bool object_form = n == FVM_MOVIECLIP_HIT_OBJECT_ARGUMENTS &&
                       (c->swf_loaded || a[FVM_MOVIECLIP_HIT_OBJECT_INDEX].type == FVM_VALUE_OBJECT);
    FVM_Result r = FVM_OK;
    if (!c->swf_loaded)
    {
        r = bounds(c, o, identity(), true, b, any, 0);
    }
    else
    { /* Reject a borrowed nonclip receiver before any argument can run script. */
        FVM_Object *data = 0;
        r = state(o, data);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    bool yes = false;
    if (object_form)
    {
        FVM_Value target = a[FVM_MOVIECLIP_HIT_OBJECT_INDEX];
        if (c->swf_loaded)
        {
            r = fvm_exec_resolve_clip(c, o, &target, 0, &target);
            if (r != FVM_OK)
            {
                return r;
            }
            if (target.type != FVM_VALUE_OBJECT)
            {
                fvm_value_boolean(out, false);
                return FVM_OK;
            }
            return fvm_exec_clip_hit_object(c, o, target.object, out);
        }
        FVM_PathBounds other;
        std::memset(&other, 0, sizeof(other));
        bool has = false;
        r = bounds(c, target.object, identity(), true, other, has, 0);
        if (r != FVM_OK)
        {
            return r;
        }
        yes = any && has && b.x_min <= other.x_max && other.x_min <= b.x_max && b.y_min <= other.y_max &&
              other.y_min <= b.y_max;
    }
    else
    {
        if (n < FVM_MOVIECLIP_HIT_POINT_ARGUMENTS)
        {
            if (!c->swf_loaded)
            {
                return FVM_INVALID_ARGUMENT;
            }
            fvm_value_boolean(out, false);
            return FVM_OK;
        }
        bool shape = n > FVM_MOVIECLIP_HIT_SHAPE_INDEX && shape_flag(a[FVM_MOVIECLIP_HIT_SHAPE_INDEX]);
        double x = 0, y = 0;
        r = args(c, n, a, FVM_MOVIECLIP_HIT_X_INDEX, 0, x);
        if (r != FVM_OK)
        {
            return r;
        }
        r = args(c, n, a, FVM_MOVIECLIP_HIT_Y_INDEX, 0, y);
        if (r != FVM_OK)
        {
            return r;
        }
        if (c->swf_loaded)
        {
            if (n > FVM_MOVIECLIP_HIT_SHAPE_INDEX)
            {
                FVM_Value flag;
                r = fvm_exec_to_boolean(c, a + FVM_MOVIECLIP_HIT_SHAPE_INDEX, &flag);
                if (r != FVM_OK)
                {
                    return r;
                }
                shape = flag.boolean != 0;
            }
            const double finite = std::numeric_limits<double>::max();
            if (!(x >= -finite && x <= finite && y >= -finite && y <= finite))
            {
                fvm_value_boolean(out, 0);
                return FVM_OK;
            }
            r = fvm_movieclip_hit_world_point(c, o, x, y);
            if (r != FVM_OK)
            {
                return r;
            }
            return fvm_exec_clip_hit_point(c, o, x, y, shape, out);
        }
        yes = any && x >= b.x_min && x <= b.x_max && y >= b.y_min && y <= b.y_max;
        if (shape)
        {
            if (!(x >= -FVM_MOVIECLIP_MAX_HIT_COORDINATE && x <= FVM_MOVIECLIP_MAX_HIT_COORDINATE &&
                  y >= -FVM_MOVIECLIP_MAX_HIT_COORDINATE && y <= FVM_MOVIECLIP_MAX_HIT_COORDINATE))
            {
                fvm_value_boolean(out, 0);
                return FVM_OK;
            }
            yes = false;
            r = fvm_movieclip_masked_shape_hit(c, o, x, y, yes);
            if (r != FVM_OK)
            {
                return r;
            }
        }
    }
    fvm_value_boolean(out, yes);
    return FVM_OK;
}


/* Linear RGBA transform inherited through the display-object hierarchy. */
struct ColorAffine
{
    double multiply[4]; /* Per-channel red/green/blue/alpha multipliers. */
    double add[4];      /* Per-channel red/green/blue/alpha offsets. */


    /* Initialize a neutral parent transform for root rendering. */
    ColorAffine()
    {
        for (unsigned int i = 0; i < 4; ++i)
        {
            multiply[i] = 1;
            add[i] = 0;
        }
    }
};


/* Compose authored color terms and mutable alpha with the parent's RGBA transform. */
FVM_Result display_color(FVM_Context *c, FVM_Object *o, FVM_Object *data, const ColorAffine &parent, ColorAffine &out)
{
    ColorAffine local;
    double alpha = 100;
    FVM_Result r = numeric(c, o, "_alpha", alpha);
    if (r != FVM_OK)
    {
        return r;
    }
    /* Preserve the affine alpha coefficient; clamp the final rendered channel instead. */
    local.multiply[3] = alpha / 100;
    if (data->properties.find("swf_color") != data->properties.end())
    {
        FVM_Object *record = 0;
        r = private_object(data, "swf_color", record);
        if (r != FVM_OK)
        {
            return r;
        }
        const char *multipliers[] = {"rm", "gm", "bm"};
        const char *offsets[] = {"ra", "ga", "ba", "aa"};
        for (unsigned int i = 0; i < 3; ++i)
        {
            r = numeric(c, record, multipliers[i], local.multiply[i]);
            if (r != FVM_OK)
            {
                return r;
            }
        }
        for (unsigned int i = 0; i < 4; ++i)
        {
            r = numeric(c, record, offsets[i], local.add[i]);
            if (r != FVM_OK)
            {
                return r;
            }
        }
    }
    for (unsigned int i = 0; i < 4; ++i)
    {
        out.multiply[i] = parent.multiply[i] * local.multiply[i];
        out.add[i] = parent.multiply[i] * local.add[i] + parent.add[i];
    }
    return FVM_OK;
}


/* Compose ancestor color transforms when the host renders a subtree in world coordinates. */
FVM_Result ancestor_color(FVM_Context *c, FVM_Object *o, ColorAffine &out)
{ /* [GC:] Borrow ancestor edges under the caller's render barrier while getters can run. */
    fvm_detail::vector<FVM_Object *> ancestors;
    /* [GC:] Traverse protected parent edges without adding persistent host roots. */
    for (FVM_Object *p = parent(o); p; p = parent(p))
    {
        if (p->owner != c || ancestors.size() >= 64 || p == o)
        {
            return FVM_INVALID_ARGUMENT;
        }
        /* [GC:] Retain the fixed traversal order until all inherited color terms are read. */
        ancestors.push_back(p);
    }
    for (size_t i = ancestors.size(); i; --i)
    { /* [GC:] Validate this ancestor's private display-state edge before reading its color. */
        FVM_Object *data = 0;
        FVM_Result r = state(ancestors[i - 1], data);
        if (r != FVM_OK)
        {
            return r;
        }
        ColorAffine next;
        r = display_color(c, ancestors[i - 1], data, out, next);
        if (r != FVM_OK)
        {
            return r;
        }
        out = next;
    }
    return FVM_OK;
}


/* Clamp a computed color component before converting it to an unsigned byte. */
unsigned char component(double value)
{
    if (!(value > 0))
    {
        return 0;
    }
    if (value >= 255)
    {
        return 255;
    }
    return (unsigned char)(value + 0.5);
}


/* Apply the composed transform to one straight-alpha vector paint color. */
FVM_RasterColor color(double rgb, double alpha, const ColorAffine &transform)
{
    unsigned long packed = packed_rgb(rgb);
    const double values[] = {
        (double)((packed >> 16) & 255), (double)((packed >> 8) & 255), (double)(packed & 255), alpha * 255 / 100};
    FVM_RasterColor result;
    result.r = component(values[0] * transform.multiply[0] + transform.add[0]);
    result.g = component(values[1] * transform.multiply[1] + transform.add[1]);
    result.b = component(values[2] * transform.multiply[2] + transform.add[2]);
    result.a = component(values[3] * transform.multiply[3] + transform.add[3]);
    return result;
}


/* Apply render-only bitmap position snapping without modifying script-visible transforms. */
FVM_Result bitmap_snap(FVM_Object *data, FVM_Affine &world)
{
    Properties::iterator i = data->properties.find("bitmap_attachment");
    if (i == data->properties.end())
    {
        return FVM_OK;
    }
    if (i->second.type != FVM_VALUE_NUMBER ||
        !(i->second.number == 0 || i->second.number == 1 || i->second.number == 2))
    {
        return FVM_INVALID_ARGUMENT;
    }
    bool snap = i->second.number == 1 ||
                (i->second.number == 0 && world.xx == 1 && world.yy == 1 && world.xy == 0 && world.yx == 0);
    if (snap)
    {
        world.x0 = std::floor(world.x0 + 0.5);
        world.y0 = std::floor(world.y0 + 0.5);
    }
    return FVM_OK;
}


#include "movieclip_text_hits.inc"
#include "movieclip_text_render.inc"
#include "movieclip_render_children.inc"
#include "movieclip_script_mask_render.inc"
#include "movieclip_scale_grid.inc"
#include "movieclip_viewport_render.inc"

/* Render the current value. */
FVM_Result render_clip(FVM_Context *c,
                  FVM_Object *o,
                  FVM_RasterSurface *surface,
                  const ColorAffine &parent_color,
                  unsigned int depth,
                  const FVM_Affine *drawing_base,
                  FVM_RasterSurface *coverage,
                  const FVM_Affine *viewport,
                  FVM_MoviePathSink sink,
                  void *sink_data, FVM_MovieRaster *recording, bool inside_grid, bool inside_mask, bool silhouette)
{
    if (!o || o->owner != c || depth > FVM_MOVIECLIP_RENDER_MAX_DEPTH)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *data = 0, *paths = 0, *children = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK || !data || data->owner != c)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!inside_mask)
    {
        FVM_Object *masked = 0;
        r = fvm_movieclip_mask_link(c, o, true, masked);
        if (r != FVM_OK || masked)
        {
            return r;
        }
    }
    if ((!drawing_base || depth) && !inside_mask)
    {
        double visible = 0;
        r = numeric(c, o, "_visible", visible);
        if (r != FVM_OK)
        {
            return r;
        }
        if (!visible)
        {
            return FVM_OK;
        }
    }
    ColorAffine transform = parent_color;
    if ((!drawing_base || depth) && !silhouette)
    {
        r = display_color(c, o, data, parent_color, transform);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    r = private_object(data, "paths", paths);
    if (r != FVM_OK)
    {
        return r;
    }
    r = private_object(data, "children", children);
    if (r != FVM_OK)
    {
        return r;
    }
    if (!paths || paths->owner != c || !children || children->owner != c)
    {
        return FVM_INVALID_ARGUMENT;
    }
    double scroll[4];
    const bool cropped = fvm_movieclip_viewport::rectangle(*data, scroll);
    if (cropped && !(scroll[2] > 0 && scroll[3] > 0))
    {
        return FVM_OK;
    }
    FVM_Affine world;
    if (drawing_base)
    {
        world = *drawing_base;
        if (depth)
        {
            FVM_Affine local;
            r = visual_matrix(c, o, local);
            if (r != FVM_OK)
            {
                return r;
            }
            world = multiply(world, local);
        }
        else if (cropped)
        {
            offset_viewport(world, scroll[0], scroll[1]);
        }
    }
    else
    {
        r = matrix(c, o, world);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    const FVM_Affine unprojected = world;
    /* Host viewport is applied after the script world matrix, once per node.
     * Normal child recursion recomputes authored world matrices, not this projected copy. */
    if (viewport)
    {
        world = multiply(*viewport, world);
    }
    if (!drawing_base || depth)
    {
        r = bitmap_snap(data, world);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    if (!inside_mask && !silhouette)
    {
        bool handled = false;
        r = render_script_mask(c, o, surface, parent_color, depth, drawing_base, viewport, world, coverage,
            sink, recording, handled);
        if (r != FVM_OK || handled)
        {
            return r;
        }
    }
    if (!inside_grid)
    {
        bool handled = false;
        r = render_scale_grid(c, o, data, surface, parent_color, depth, drawing_base, coverage, sink,
            recording, unprojected, world, viewport, silhouette, handled);
        if (r != FVM_OK || handled)
        {
            return r;
        }
    }
    FVM_MovieRaster *parent_recording = recording;
    const size_t first_paint = fvm_movie_raster_count(parent_recording);
    MaskRecording temporary;
    if (cropped)
    {
        if (coverage || sink)
        {
            return FVM_UNSUPPORTED;
        }
        const FVM_PathBounds box = {scroll[0], scroll[1], scroll[0] + scroll[2], scroll[1] + scroll[3]};
        r = viewport_group(surface, box, world, temporary, recording);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    FVM_MovieEffectLayer effects;
    r = inside_grid || silhouette ? FVM_OK : effects.begin(data, surface, coverage != 0 || sink != 0, recording, viewport);
    if (r != FVM_OK)
    {
        return r;
    }
    if (!silhouette)
    {
        r = viewport_background(c, o, data, surface, coverage, sink, sink_data, recording, world, transform);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    if (!silhouette && !coverage && !sink)
    {
        r = render_snapshot_selection(c, *data, world, transform, surface, recording);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    FVM_Object *published = display_value(o);
    if (published != o)
    {
        if (silhouette)
        {
            return FVM_OK;
        }
        if (sink)
        {
            return FVM_UNSUPPORTED;
        }
        r = render_text(c, published, world, transform, depth, surface, coverage, recording);
        return finish_viewport(temporary, surface, r == FVM_OK ? effects.finish(surface) : r);
    }
    for (Slots::iterator i = paths->indexed.begin(); i != paths->indexed.end(); ++i)
    {
        if (i->second.type != FVM_VALUE_OBJECT)
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Object *part = i->second.object;
        FVM_Path *p = 0;
        r = path(c, part, world, &p);
        if (r != FVM_OK)
        {
            return r;
        }


        OwnedPath ownership(p);
        if (sink && (part->properties.find("bitmap") != part->properties.end() ||
                     part->properties.find("gradient") != part->properties.end() ||
                     part->properties.find("lineBitmap") != part->properties.end() ||
                     part->properties.find("lineGradient") != part->properties.end()))
        {
            return FVM_UNSUPPORTED;
        }
        double fill = 0, stroke = 0, rgb = 0, a = 0, width = 0;
        r = numeric(c, part, "fill", fill);
        if (r == FVM_OK && silhouette)
        {
            if (fill)
            {
                FVM_Value rule;
                const int even_odd = field(part, "even_odd", rule) == FVM_OK &&
                    rule.type == FVM_VALUE_NUMBER && rule.number != 0;
                const FVM_RasterColor opaque = {255, 255, 255, 255};
                r = fvm_movie_raster_path(recording, p, opaque, 0, even_odd, c->stage_quality != FVM_STAGE_QUALITY_LOW);
            }
            if (r != FVM_OK)
            {
                return r;
            }
            continue;
        }
        if (r == FVM_OK)
        {
            r = numeric(c, part, "stroke", stroke);
        }
        if (r == FVM_OK && fill)
        {
            r = numeric(c, part, "rgb", rgb);
            if (r == FVM_OK)
            {
                r = numeric(c, part, "alpha", a);
            }
            if (r == FVM_OK)
            {
                FVM_Value rule;
                int even_odd =
                    field(part, "even_odd", rule) == FVM_OK && rule.type == FVM_VALUE_NUMBER && rule.number != 0;
                if (part->properties.find("bitmap") != part->properties.end())
                {
                    r = fvm_movieclip_bitmap_draw(
                        c, part, world, p, surface, transform.multiply, transform.add, even_odd,
                            0, FVM_STROKE_CAP_ROUND, FVM_STROKE_JOIN_ROUND, recording);
                }
                else if (part->properties.find("gradient") != part->properties.end())
                {
                    r = fvm_movieclip_gradient_draw(
                        c, part, world, p, surface, transform.multiply, transform.add, even_odd,
                            0, FVM_STROKE_CAP_ROUND, FVM_STROKE_JOIN_ROUND, recording);
                }
                else
                {
                    r = sink ? sink(sink_data, p, color(rgb, a, transform), 0, even_odd)
                             : recording ? fvm_movie_raster_path(recording, p, color(rgb, a, transform),
                                 0, even_odd, c->stage_quality != FVM_STAGE_QUALITY_LOW)
                             : fvm_path_draw_quality(p,
                                                     surface,
                                                     color(rgb, a, transform),
                                                     0,
                                                     even_odd,
                                                     c->stage_quality != FVM_STAGE_QUALITY_LOW);
                }
                if (r == FVM_OK && coverage)
                {
                    FVM_RasterColor opaque = {255, 255, 255, 255};
                    r = fvm_path_draw_quality(
                        p, coverage, opaque, 0, even_odd, c->stage_quality != FVM_STAGE_QUALITY_LOW);
                }
            }
        }
        if (r == FVM_OK && stroke)
        {
            FVM_StrokeCaps cap;
            unsigned join = FVM_STROKE_JOIN_ROUND;
            double miter_limit = FVM_STROKE_MITER_DEFAULT_LIMIT;
            unsigned scale_mode = FVM_STROKE_SCALE_NORMAL;
            unsigned pixel_hinting = 0;
            r = stroke_selectors(part, cap, join, miter_limit, scale_mode, pixel_hinting);
            if (r != FVM_OK)
            {
                return r;
            }
            r = numeric(c, part, "lineRgb", rgb);
            if (r == FVM_OK)
            {
                r = numeric(c, part, "lineAlpha", a);
            }
            if (r == FVM_OK)
            {
                r = numeric(c, part, "width", width);
            }
            if (r == FVM_OK && width < 0)
            {
                return FVM_INVALID_ARGUMENT;
            }
            double effective = r == FVM_OK ? stroke_width(width, world, scale_mode) : 0;
            if (pixel_hinting && effective > 0)
            {
                r = hint_stroke(p, effective);
            }
            if (r == FVM_OK && effective > 0)
            {
                if (part->properties.find("lineBitmap") != part->properties.end())
                {
                    r = fvm_movieclip_bitmap_draw(c,
                                                  part,
                                                  world,
                                                  p,
                                                  surface,
                                                  transform.multiply,
                                                  transform.add,
                                                  0,
                                                  effective,
                                                  cap,
                                                  join, recording, miter_limit);
                }
                else if (part->properties.find("lineGradient") != part->properties.end())
                {
                    r = fvm_movieclip_gradient_draw(c,
                                                    part,
                                                    world,
                                                    p,
                                                    surface,
                                                    transform.multiply,
                                                    transform.add,
                                                    0,
                                                    effective,
                                                    cap,
                                                    join, recording, miter_limit);
                }
                else
                {
                    if (sink && (cap.start != FVM_STROKE_CAP_ROUND || cap.end != FVM_STROKE_CAP_ROUND ||
                        join != FVM_STROKE_JOIN_ROUND))
                    {
                        return FVM_UNSUPPORTED;
                    }
                    r = sink ? sink(sink_data, p, color(rgb, a, transform), effective, 0)
                             : recording ? fvm_movie_raster_path(recording, p, color(rgb, a, transform),
                                 effective, 0, c->stage_quality != FVM_STAGE_QUALITY_LOW,
                                 cap, join, miter_limit)
                             : fvm_path_draw_quality(p,
                                                     surface,
                                                     color(rgb, a, transform),
                                                     effective,
                                                     0,
                                                     c->stage_quality != FVM_STAGE_QUALITY_LOW,
                                                     cap,
                                                     join,
                                                     miter_limit);
                }
            }
            if (r == FVM_OK && coverage && effective > 0)
            {
                FVM_RasterColor opaque = {255, 255, 255, 255};
                r = fvm_path_draw_quality(p,
                                          coverage,
                                          opaque,
                                          effective,
                                          0,
                                          c->stage_quality != FVM_STAGE_QUALITY_LOW,
                                          cap,
                                          join,
                                          miter_limit);
            }
        }
        if (r != FVM_OK)
        {
            return r;
        }
    }
    /* [GC:] Child identities are captured after this node's drawing getters. */
    const FVM_Affine &child_base = viewport ? unprojected : world;
    r = render_children(c, o, data, children, surface, transform, depth, drawing_base ? &child_base : 0,
        coverage, viewport, sink, sink_data, recording, silhouette);
    if (r != FVM_OK)
    {
        return r;
    }
    if (parent_recording && !drawing_base)
    {
        Properties::const_iterator tag = o->properties.find("_dragRasterKey");
        if (tag != o->properties.end() && tag->second.type == FVM_VALUE_NUMBER &&
            tag->second.number >= FVM_DESKTOP_RASTER_INDICATOR &&
            tag->second.number <= FVM_DESKTOP_RASTER_MAX_KEY && tag->second.number != 0)
        {
            Properties::const_iterator w = o->properties.find("_dragRasterWidth");
            Properties::const_iterator h = o->properties.find("_dragRasterHeight");
            Properties::const_iterator t = o->properties.find("_dragRasterHeader");
            const double width = w != o->properties.end() && w->second.type == FVM_VALUE_NUMBER ? w->second.number : 0;
            const double height = h != o->properties.end() && h->second.type == FVM_VALUE_NUMBER ? h->second.number : 0;
            const double header = t != o->properties.end() && t->second.type == FVM_VALUE_NUMBER ? t->second.number : 0;
            fvm_movie_raster_mark(parent_recording, (int)tag->second.number, first_paint, world, width, height, header);
        }
    }
    return finish_viewport(temporary, surface, effects.finish(surface));
}


/* EN: Render an AVM1 clip in its normal painter order and optionally mark
 * the completed subtree on the detached debugger recording.
 * RU: Отрисовать клип в штатном порядке и сохранить диапазон поддерева
 * при записи независимого кадра отладки. */
FVM_Result render(FVM_Context *c, FVM_Object *o, FVM_RasterSurface *surface, const ColorAffine &parent_color,
    unsigned int depth, const FVM_Affine *drawing_base, FVM_RasterSurface *coverage, const FVM_Affine *viewport,
    FVM_MoviePathSink sink, void *sink_data, FVM_MovieRaster *recording, bool inside_grid, bool inside_mask, bool silhouette)
{
    const unsigned long id = !silhouette && fvm_movie_raster_captures_clips(recording) ? fvm_debug_clip_id(c, o) : 0;
    const size_t first = id ? fvm_movie_raster_count(recording) : 0;
    const FVM_Result result = render_clip(c, o, surface, parent_color, depth, drawing_base, coverage, viewport,
        sink, sink_data, recording, inside_grid, inside_mask, silhouette);
    return result == FVM_OK && id ? fvm_movie_raster_clip_span(recording, id, first) : result;
}


#include "movieclip_actions.inc"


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


/* [GC:] EN: Project and enter one timeline frame. The caller retains o, data and
 * frames. Use the shared work budget and lift root_guard for rooted constructors.
 * Honor already applied removals and return the entered AS3 frame through
 * avm2_frame, or zero when none ran.
 * RU: Построить и запустить один кадр. Вызывающий удерживает o, data и frames.
 * Использовать общий бюджет и приостановить root_guard в удерживаемых конструкторах.
 * Учесть уже выполненные удаления и записать номер кадра AS3 в avm2_frame либо ноль. */
FVM_Result advance_frame(FVM_Context *c, FVM_Object *o, FVM_Object *data, FVM_Object *frames,
                         FVM_ExecutionWorkScope &work, FVM_NativeCallGuard *root_guard,
                         const FVM_SceneRemovals &removals, unsigned long &avm2_frame,
                         const unsigned long *selected = 0)
{
    unsigned long current = 0, total = 0;
    FVM_Result r = integer_field(data, "frame", FVM_MOVIECLIP_MAX_FRAMES, current);
    if (r != FVM_OK)
    {
        return r;
    }
    r = integer_field(data, "total", FVM_MOVIECLIP_MAX_FRAMES, total);
    if (r != FVM_OK || !total || current < 1 || current > total)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *domain = c->avm2_domains ? fvm_avm2_timeline_domain(data) : 0;
    FVM_AVM2Movie *movie = domain ? fvm_avm2_domain_plan(domain) : 0;
    if (movie && movie->fault != FVM_OK)
    {
        return movie->fault;
    }
    r = run_initializers(c, data, work);
    if (r != FVM_OK)
    {
        return r;
    }
    FVM_Value entered, playing;


    /* Computation / Вычисление и обновление состояния. */
    field(data, "entered", entered);
    field(data, "playing", playing);
    const bool continuing = removals.count && current < total && removals.frame == current + 1;
    const bool advances = selected ? *selected != 0 : (playing.number && total > 1) || continuing;
    const bool entered_this_tick = !entered.number || advances;
    if (entered_this_tick)
    {
        const unsigned long target = entered.number ? (selected ? *selected : (current == total ? 1 : current + 1)) : current;
        const fvm_avm2::FrameConstruction *construction = movie ? fvm_avm2::FramePhases::construction(*c) : 0;
        const bool projected = construction && construction->prepared(*o, target);
        fvm_avm2::TimelineEvents events(movie && !projected ? o : 0, work);
        r = events.before_frame(entered.number != 0);
        if (r != FVM_OK)
        {
            return r;
        }
        if (entered.number)
        {
            current = target;
            data->properties["frame"] = number(current);
        }
        bool loop = entered.number && current == 1;
        if (!projected && (entered.number || !movie || !fvm_avm2_scene_prepared(data, current)))
        {
            const size_t consumed = removals.frame == current ? removals.count : 0;
            r = fvm_movieclip_scene_run(c, o, current, loop, consumed);
        }
        if (r == FVM_OK)
        {
            r = events.after_projection();
        }
        if (r != FVM_OK)
        {
            return r;
        }
        data->properties["entered"] = number(1);
        r = fvm_movieclip_sound_run(c, o, frames, current);
        if (r == FVM_OK)
        {
            r = fvm_movieclip_stream_run(c, o, frames, current);
        }
        if (r != FVM_OK)
        {
            return r;
        }
        if (movie && root_guard)
        {
            FVM_NativeCallGuard::RootedRegion rooted(*root_guard);
            r = fvm_avm2_enter_frame(c, o, domain, current, work);
            if (r == FVM_OK)
            {
                r = events.deliver();
            }
        }
        else if (movie)
        {
            r = fvm_avm2_enter_frame(c, o, domain, current, work);
            if (r == FVM_OK)
            {
                r = events.deliver();
            }
        }
        if (r != FVM_OK)
        {
            return r;
        }
        Slots::iterator entry = frames->indexed.find(current);
        if (entry != frames->indexed.end())
        { /* [GC:] Capture immutable code values before the first block can replace its frame. */
            fvm_detail::vector<FVM_Value> blocks;
            bool segmented = false;
            r = snapshot_frame_blocks(
                c, entry->second.type == FVM_VALUE_OBJECT ? entry->second.object : 0, blocks, segmented, work);
            if (r != FVM_OK)
            {
                return r;
            }
            for (size_t index = 0; index < blocks.size(); ++index)
            { /* Keep native single-code tick accounting unchanged; segmented frames charge entry. */
                if (segmented)
                {
                    r = work.step();
                    if (r != FVM_OK)
                    {
                        return r;
                    }
                }
                r = execute_frame_block(c, o, blocks[index]);
                if (r != FVM_OK)
                {
                    return r;
                }
            }
        }
    }
    avm2_frame = movie && entered_this_tick ? current : 0;
    return FVM_OK;
}


/* [GC:] EN: Advance clip o at depth under work and queue its AVM2 frame script.
 * root_guard identifies the traversal barrier lifted during rooted constructors.
 * RU: Продвинуть o на глубине depth с бюджетом work и отложить кадровый скрипт AVM2.
 * root_guard указывает барьер обхода, приостанавливаемый в удерживаемых конструкторах. */
FVM_Result advance(FVM_Context *c, FVM_Object *o, unsigned int depth, FVM_ExecutionWorkScope &work,
                   FVM_NativeCallGuard *root_guard, fvm_avm2::FramePhases &phases)
{
    FVM_Result charged = work.step();
    if (charged != FVM_OK)
    {
        return charged;
    }
    FVM_Object *checked = 0;
    if (!o || o->owner != c || state(o, checked) != FVM_OK || checked->owner != c)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (static_art(o))
    {
        return fvm_textfield_pull(c, fvm_movieclip_text_field(o));
    }
    if (depth > FVM_MOVIECLIP_ADVANCE_MAX_DEPTH)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *data = 0, *frames = 0, *children = 0;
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
    r = private_object(data, "children", children);
    if (r != FVM_OK)
    {
        return r;
    }
    if (!frames || frames->owner != c || !children || children->owner != c)
    {
        return FVM_INVALID_ARGUMENT;
    }
    /* [GC:] A descendant may reach an AVM2 safe point after a callback replaces this content. */
    FVM_Context *root_context = root_guard ? c : 0;
    FVM_ObjectRootScope clip_root(root_context, o), data_root(root_context, data);
    FVM_ObjectRootScope frames_root(root_context, frames), children_root(root_context, children);
    unsigned long current = phases.early_frame(*o, *data);
    if (!current && !phases.frame_held(*o, *data))
    {
        const FVM_SceneRemovals removals = phases.early_removals(*o, *data);
        unsigned long selected = 0;
        const bool planned = phases.selected_frame(*o, *data, selected);
        r = advance_frame(c, o, data, frames, work, root_guard, removals, current, planned ? &selected : 0);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    if (current)
    {
        phases.schedule(*o, *data, current);
    }
    /* Retained onClipEvent(enterFrame) bytecode precedes the optional named handler.
     * No table means no additional work, preserving native-only tick accounting. */
    r = dispatch_clip_actions(c, o, FVM_CLIP_EVENT_ENTER_FRAME, 0, work);
    if (r != FVM_OK)
    {
        return r;
    }
    /* Resolve once through the method dispatcher, retaining the defining owner for super.
     * Missing/noncallable handlers are ignored without global fallback. */
    r = work.step();
    if (r != FVM_OK)
    {
        return r;
    }
    r = fvm_object_call_optional(c, o, "onEnterFrame");
    if (r != FVM_OK)
    {
        return r;
    }
    /* Charge before allocating a snapshot; callbacks have already committed the parent tick. */
    if (children->owner != c || children->indexed.size() > FVM_MOVIECLIP_ADVANCE_MAX_CHILDREN)
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (Slots::const_iterator i = children->indexed.begin(); i != children->indexed.end(); ++i)
    {
        r = work.step();
        if (r != FVM_OK)
        {
            return r;
        }
    }
    Slots snapshot = children->indexed;
    fvm_detail::vector<unsigned long> order;
    fvm_detail::vector<FVM_Value> retained_children;
    if (root_guard)
    {
        retained_children.reserve(snapshot.size());
    }
    fvm_detail::map<size_t, bool> seen;
    /* Validate the complete local snapshot before the first child callback, without script lookup. */
    for (Slots::const_iterator i = snapshot.begin(); i != snapshot.end(); ++i)
    {
        FVM_Object *child = i->second.type == FVM_VALUE_OBJECT ? i->second.object : 0;
        FVM_Object *child_data = 0;
        if (!child || child == o || child->owner != c || state(child, child_data) != FVM_OK || child_data->owner != c ||
            seen.find(reinterpret_cast<size_t>(child)) != seen.end())
        {
            return FVM_INVALID_ARGUMENT;
        }
        seen[reinterpret_cast<size_t>(child)] = true;
        order.push_back(i->first);
        if (root_guard)
        {
            retained_children.push_back(i->second);
        }
    }
    r = fvm_depth_order::sort(order, work);
    if (r != FVM_OK)
    {
        return r;
    }
    /* [GC:] Keep captured siblings valid while any descendant runs AVM2. */
    FVM_ValueVectorRootScope sibling_roots(root_context, retained_children);
    for (size_t i = 0; i < order.size(); ++i)
    {
        FVM_Object *child = snapshot.find(order[i])->second.object;
        if (parent(child) != o)
        {
            continue;
        }
        /* A parent may remove itself; physical child links alone do not reveal that detachment. */
        r = work.step();
        if (r != FVM_OK)
        {
            return r;
        }
        bool removed = false;
        r = fvm_movieclip_scene_removed(c, child, &removed);
        if (r != FVM_OK)
        {
            return r;
        }
        if (removed)
        {
            continue;
        }
        r = advance(c, child, depth + 1, work, root_guard, phases);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    return fvm_movie_loader_init_frame(c, o, data);
}


/* Compute and return constructor. */
FVM_Result constructor(FVM_Context *c, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *out, void *ud)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Value proto;
    FVM_Result r = fvm_object_get(c, (FVM_Object *)ud, "prototype", &proto);
    if (r != FVM_OK)
    {
        return r;
    }
    if (proto.type != FVM_VALUE_OBJECT)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *o = 0;
    r = make(c, "", FVM_MOVIECLIP_DEFAULT_FRAMES, proto.object, &o);
    if (r == FVM_OK)
    {
        *out = object(o);
    }
    return r;
}


/* [GC:] Attach a live bitmap as a hidden static display node at the requested signed depth. */
FVM_Result
attach_bitmap(FVM_Context *c, FVM_Object *parent_clip, unsigned n, const FVM_Value *args_in, FVM_Value *out, void *)
{
    fvm_value_undefined(out);
    if (n < 2 || args_in[0].type != FVM_VALUE_OBJECT || !args_in[0].object || args_in[0].object->owner != c)
    {
        return FVM_INVALID_ARGUMENT;
    }


    /* [GC:] Keep the texture, parent and unpublished node alive across coercions and allocations.
     */
    FVM_NativeCallGuard guard(c);
    double depth = 0;
    FVM_Result r = args(c, n, args_in, 1, 0, depth);
    if (r != FVM_OK)
    {
        return r;
    }
    if (depth < FVM_MOVIECLIP_MIN_PUBLIC_DEPTH || depth > FVM_MOVIECLIP_MAX_PUBLIC_DEPTH || depth != std::floor(depth))
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned snapping = 0;
    if (n > 2 && args_in[2].type != FVM_VALUE_UNDEFINED)
    {
        FVM_Value mode;
        r = fvm_value_to_string(c, args_in + 2, &mode);
        if (r != FVM_OK)
        {
            return r;
        }
        size_t length = fvm_string_size(mode);
        if (length == 6 && !std::memcmp(mode.string, "always", 6))
        {
            snapping = 1;
        }
        else if (length == 5 && !std::memcmp(mode.string, "never", 5))
        {
            snapping = 2;
        }
        else if (!(length == 4 && !std::memcmp(mode.string, "auto", 4)))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    /* [GC:] Resolve the texture after user-controlled option/depth coercions can dispose it. */
    FVM_BitmapState *pixels = fvm_bitmap_paint_source(args_in[0].object);
    if (!pixels || pixels->disposed)
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned width = pixels->width, height = pixels->height;
    bool smoothing = n > 3 && shape_flag(args_in[3]);
    /* [GC:] The unpublished static node inherits the parent's transported MovieClip prototype. */
    FVM_Object *node = 0;
    r = make(c, "", 1, parent_clip->prototype, &node);
    if (r != FVM_OK)
    {
        return r;
    }
    /* [GC:] The node owns its private state even before the parent's child table adopts it. */
    FVM_Object *data = node->resource_result.object;
    data->properties["static_art"] = number(1);
    data->properties["bitmap_attachment"] = number(snapping);
    data->properties["playing"] = number(0);
    FVM_Value fill_args[4];
    /* [GC:] Supply the same managed source instance rather than copying its pixel allocation. */
    fill_args[0] = args_in[0];
    fvm_value_undefined(fill_args + 1);
    fvm_value_boolean(fill_args + 2, 0);
    fvm_value_boolean(fill_args + 3, smoothing);
    FVM_Value result;
    r = fvm_movieclip_bitmap_begin(c, node, 4, fill_args, &result, 0);
    if (r != FVM_OK)
    {
        return r;
    }
    const double vertices[] = {0, 0, (double)width, 0, (double)width, (double)height, 0, (double)height, 0, 0};
    for (unsigned i = 0; i < 10; i += 2)
    {
        FVM_Value vertex[2];
        fvm_value_number(vertex, vertices[i]);
        fvm_value_number(vertex + 1, vertices[i + 1]);
        r = drawing(c, node, 2, vertex, &result, i ? FVM_PATH_LINE : FVM_PATH_MOVE);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    r = end_fill(c, node, 0, 0, &result, 0);
    if (r != FVM_OK)
    {
        return r;
    }
    /* [GC:] Publish only the fully constructed hidden node, replacing the old depth atomically. */
    return publish_child(c, parent_clip, node, "", (long)depth);
}


#include "movieclip_snapshot.inc"
#include "movieclip_host_layers.inc"

/* Define Method struct and its representation. */
struct Method
{
    const char *name;
    FVM_NativeFunction callback;
};

const Method methods[] = {{"toString", clip_string},
                          {"getDepth", get_depth},
                          {"getNextHighestDepth", next_depth},
                          {"getInstanceAtDepth", at_depth},
                          {"createEmptyMovieClip", create_child},
                          {"removeMovieClip", remove},
                          {"swapDepths", swap_depths},
                          {"localToGlobal", fvm_movieclip_local_global},
                          {"globalToLocal", fvm_movieclip_global_local},
                          {"play", play},
                          {"stop", stop},
                          {"gotoAndPlay", goto_play},
                          {"gotoAndStop", goto_stop},
                          {"nextFrame", next},
                          {"prevFrame", previous},
                          {"beginFill", fill},
                          {"endFill", end_fill},
                          {"lineStyle", line_style},
                          {"moveTo", move_to},
                          {"lineTo", line_to},
                          {"curveTo", curve_to},
                          {"clear", clear},
                          {"getBounds", bounds_method},
                          {"getRect", rect_method},
                          {"hitTest", hit},
                          {"attachMovie", attach_movie},
                          {"duplicateMovieClip", duplicate_movie},
                          {"beginGradientFill", fvm_movieclip_gradient_begin},
                          {"beginBitmapFill", fvm_movieclip_bitmap_begin},
                          {"attachBitmap", attach_bitmap},
                          {"startDrag", fvm_movieclip_start_drag},
                          {"stopDrag", fvm_movieclip_stop_drag},
                          {"getBytesLoaded", fvm_movieclip_bytes_loaded},
                          {"getBytesTotal", fvm_movieclip_bytes_total},
                          {"getSWFVersion", fvm_movieclip_swf_version},
                          {"lineGradientStyle", fvm_movieclip_line_gradient_begin},
                          {"createTextField", create_text_field},
                          {"getChildDepthAtPoint", pick_child_depth},
                          {"getTextScalarAtPoint", pick_text_scalar},
                          {"snapshotBitmap", snapshot_bitmap},
                          {"cubicCurveTo", cubic_curve_to},
                          {"setMask", fvm_movieclip_set_mask}};
} // namespace


/* [GC:] EN/RU: See movieclip_scene.hpp. / См. movieclip_scene.hpp. */
FVM_Result fvm_movieclip_scene_apply_seek(FVM_Object &clip, FVM_ExecutionWorkScope &work,
                                         FVM_NativeCallGuard &guard, const FVM_SceneRemovals &removals,
                                         unsigned long &frame)
{
    using namespace fvm_movieclip_storage;
    frame = 0;
    FVM_Object *data = 0, *frames = 0;
    FVM_Result status = state(&clip, data);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_Value entered;
    status = field(data, "entered", entered);
    if (status != FVM_OK || entered.type != FVM_VALUE_NUMBER || entered.number || !fvm_avm2_timeline_domain(data))
    {
        return status;
    }
    status = private_object(data, "frames", frames);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope clip_root(clip.owner, &clip), data_root(clip.owner, data), frames_root(clip.owner, frames);
    return advance_frame(clip.owner, &clip, data, frames, work, &guard, removals, frame);
}


/* [GC:] EN/RU: See movieclip_scene.hpp. / См. movieclip_scene.hpp. */
FVM_Result fvm_movieclip_scene_advance_departing(FVM_Object &clip, FVM_Object &data, unsigned long selected,
                                                 FVM_ExecutionWorkScope &work, FVM_NativeCallGuard &guard,
                                                 unsigned long &frame)
{
    using namespace fvm_movieclip_storage;
    FVM_Object *frames = 0;
    const FVM_Result result = private_object(&data, "frames", frames);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope data_root(clip.owner, &data), frames_root(clip.owner, frames);
    const FVM_SceneRemovals none = {0, 0};
    return advance_frame(clip.owner, &clip, &data, frames, work, &guard, none, frame, &selected);
}


/* [GC:] EN/RU: See movieclip_scene.hpp. / См. movieclip_scene.hpp. */
FVM_Result fvm_movieclip_scene_enter_loaded(FVM_Context *context, FVM_Object *clip, FVM_ExecutionWorkScope &work)
{
    FVM_NativeCallGuard guard(context);
    FVM_Context *owner = context->avm2_domains ? context : 0;
    FVM_ObjectRootScope retained(owner, clip);
    fvm_avm2::FramePhases phases(owner, work, guard);
    const FVM_Result result = advance(context, clip, 0, work, owner ? &guard : 0, phases);
    const fvm_detail::vector<FVM_Object *> levels;
    return result == FVM_OK && owner ? phases.finish(*clip, levels) : result;
}


/* [GC:] EN/RU: See movieclip.h. / См. movieclip.h. */
extern "C" FVM_Result fvm_movieclip_load_child_swf(FVM_Context *c, FVM_Object *parent_clip,
    const void *bytes, size_t size, const char *source, FVM_Object **out)
{
    if (!c || !parent_clip || parent_clip->owner != c || !source || !*source || !out ||
        c->destroying || c->gc_collecting || c->gc_releasing)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_ObjectRootScope parent_root(c, parent_clip);
        FVM_Value depth;
        FVM_Result status = next_depth(c, parent_clip, 0, NULL, &depth, NULL);
        if (status != FVM_OK || depth.number > FVM_MOVIECLIP_MAX_PUBLIC_DEPTH)
        {
            return status == FVM_OK ? FVM_UNSUPPORTED : status;
        }
        char name[32];
        snprintf(name, sizeof(name), "loaded%lu", (unsigned long)depth.number);
        FVM_Object *child;
        status = bytes ? fvm_swf::import_from(c, bytes, size, name, 0, source, &child, true) : FVM_INVALID_ARGUMENT;
        if (status == FVM_OK)
        {
            FVM_ObjectRootScope root(c, child);
            status = publish_child(c, parent_clip, child, name, (long)depth.number);
            if (status == FVM_OK)
            {
                *out = child;
            }
        }
        return status;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* Compose intrinsic world geometry under the caller's root/native-barrier scope. */
FVM_Result fvm_movieclip_world_matrix(FVM_Context *c, FVM_Object *clip, FVM_Affine &out)
{
    return matrix(c, clip, out);
}


/* Bridge explicit rooted operands to the intrinsic construction routine, without method lookup. */
FVM_Result fvm_movieclip_duplicate_instance(FVM_Context *c,
                                            FVM_Object *clip,
                                            const FVM_Value *name,
                                            const FVM_Value *depth,
                                            const FVM_Value *initial,
                                            FVM_Value *out)
{
    FVM_Value values[FVM_MOVIECLIP_DUPLICATE_ARGUMENT_CAPACITY];
    values[FVM_MOVIECLIP_DUPLICATE_NAME_INDEX] = *name;
    values[FVM_MOVIECLIP_DUPLICATE_DEPTH_INDEX] = *depth;
    if (initial)
    {
        values[FVM_MOVIECLIP_DUPLICATE_INITIAL_INDEX] = *initial;
    }
    return duplicate_instance(c,
                              clip,
                              initial ? FVM_MOVIECLIP_DUPLICATE_ARGUMENT_CAPACITY
                                      : FVM_MOVIECLIP_DUPLICATE_REQUIRED_ARGUMENTS,
                              values,
                              out,
                              0);
}


/* EN: Undo a clip's Scale9 deformation before testing its ordinary child geometry.
 * RU: Обратить деформацию Scale9 перед проверкой обычной геометрии потомков. */
FVM_Result fvm_movieclip_grid_point(FVM_Context *c, FVM_Object *clip, double &x, double &y)
{
    FVM_Object *data = 0;
    FVM_Result result = state(clip, data);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_PathBounds center;
    bool present = false;
    result = scale_grid_rect(c, clip, data, center, present);
    if (result != FVM_OK || !present)
    {
        return result;
    }
    FVM_Affine world;
    result = matrix(c, clip, world);
    FVM_MovieScaleGrid grid;
    bool active = false;
    if (result == FVM_OK)
    {
        result = prepare_scale_grid(c, clip, data, world, grid, active);
    }
    if (result != FVM_OK || !active || !invert(grid.oriented))
    {
        return result;
    }
    const FVM_Affine &inverse = grid.oriented;
    const double local_x = fvm_movie_scale_unproject(grid.x, inverse.xx * x + inverse.xy * y + inverse.x0);
    const double local_y = fvm_movie_scale_unproject(grid.y, inverse.yx * x + inverse.yy * y + inverse.y0);
    x = world.xx * local_x + world.xy * local_y + world.x0;
    y = world.yx * local_x + world.yy * local_y + world.y0;
    return FVM_OK;
}


#include "movieclip_viewport_hit.inc"


/* Read world-space geometry; callers retain the instance and block collection. */
FVM_Result fvm_movieclip_world_bounds(FVM_Context *c, FVM_Object *clip, FVM_PathBounds &out, bool &any)
{
    return bounds(c, clip, identity(), true, out, any, 0);
}


/* EN/RU: See movieclip_state.hpp. / См. movieclip_state.hpp. */
FVM_Result fvm_movieclip_query_bounds(FVM_Context *context, FVM_Object *clip, const FVM_Affine &space,
                                     bool transform, bool stroke, FVM_PathBounds &out)
{
    std::memset(&out, 0, sizeof(out));
    bool any = false;
    return bounds(context, clip, space, stroke, out, any, 0, false, transform);
}


/* Read painted world-space geometry under the caller's collector barrier. */
FVM_Result fvm_movieclip_world_shape_hit(FVM_Context *c, FVM_Object *clip, double x, double y, bool &yes)
{
    return shape_hit(c, clip, x, y, yes, 0);
}


/* [GC:] EN/RU: See movieclip_state.hpp. / См. movieclip_state.hpp. */
FVM_Result fvm_movieclip_own_shape_hit(FVM_Context *context, FVM_Object *clip, double x, double y, bool &inside)
{
    inside = false;
    return shape_hit(context, clip, x, y, inside, 0, false, false, false, true);
}


/* [GC:] EN/RU: See movieclip_state.hpp. / См. movieclip_state.hpp. */
FVM_Result fvm_movieclip_mask_outline_hit(FVM_Context *context, FVM_Object *mask, double x, double y, bool &inside)
{
    inside = false;
    return shape_hit(context, mask, x, y, inside, 0, true);
}


/* [GC:] EN/RU: See movieclip_state.hpp. / См. movieclip_state.hpp. */
FVM_Result fvm_movieclip_masked_shape_hit(FVM_Context *context, FVM_Object *clip, double x, double y, bool &inside)
{
    inside = false;
    unsigned int length = 0;
    for (FVM_Object *node = clip; node; node = parent(node))
    {
        if (++length > FVM_MOVIECLIP_GEOMETRY_MAX_DEPTH)
        {
            return FVM_INVALID_ARGUMENT;
        }
        bool allowed = false;
        const FVM_Result result = fvm_movieclip_point_in_masks(context, node, x, y, allowed);
        if (result != FVM_OK || !allowed)
        {
            return result;
        }
    }
    return shape_hit(context, clip, x, y, inside, 0, false, true);
}


/* [GC:] Expose the validated managed state without publishing a new host ownership claim. */
FVM_Result fvm_movieclip_scene_state(FVM_Object *o, FVM_Object **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return state(o, *out);
}


/* [GC:] Normalize the parent's child slot table before direct SWF depth lookup. */
FVM_Result fvm_movieclip_scene_children(FVM_Object *o, FVM_Object **out)
{
    if (!out || !o || !o->owner)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *data = 0, *children = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK || data->owner != o->owner)
    {
        return FVM_INVALID_ARGUMENT;
    }
    r = private_object(data, "children", children);
    if (r != FVM_OK || children->owner != o->owner)
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned long bias = 0;
    r = slot_bias(data, bias);
    if (r != FVM_OK)
    {
        return r;
    }
    /* Normalized tables keep their caller's existing snapshot-bound timing. */
    if (!bias && children->indexed.size() > FVM_MOVIECLIP_ADVANCE_MAX_CHILDREN)
    {
        return FVM_INVALID_ARGUMENT;
    }
    /* A legacy table is copied by ensure_slot_bias. Precharge the full bounded copy
     * before any migration so exhausted work/worker stop leaves both maps untouched. */
    if (!bias && !children->indexed.empty())
    {


        FVM_ExecutionWorkScope work(o->owner);
        for (Slots::const_iterator i = children->indexed.begin(); i != children->indexed.end(); ++i)
        {
            r = work.step();
            if (r != FVM_OK)
            {
                return r;
            }
        }
        r = ensure_slot_bias(data, children);
    }
    else
    {
        r = ensure_slot_bias(data, children);
    }
    if (r == FVM_OK)
    {
        *out = children;
    }
    return r;
}


/* Apply matrix/color/ratio/name fields supplied by one composed or incremental placement. */
FVM_Result fvm_movieclip_scene_update(FVM_Context *c, FVM_Object *o, FVM_Object *placement)
{
    if (!c || !o || o->owner != c || !placement || placement->owner != c)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *data = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    if (placement->properties.find("clip_actions") != placement->properties.end())
    {
        if (static_art(o))
        {
            return FVM_UNSUPPORTED;
        }
        FVM_Object *events = 0;
        r = private_object(placement, "clip_actions", events);
        if (r != FVM_OK || events->owner != c)
        {
            return FVM_INVALID_ARGUMENT;
        }
        /* [GC:] Replacement publishes a managed edge; an active delivery keeps its own snapshot. */
        data->properties["clip_actions"] = object(events);
    }
    if (placement->properties.find("matrix") != placement->properties.end())
    {
        FVM_Object *record = 0;
        r = private_object(placement, "matrix", record);
        if (r != FVM_OK)
        {
            return r;
        }
        FVM_Affine matrix;
        r = numeric(c, record, "xx", matrix.xx);
        if (r == FVM_OK)
        {
            r = numeric(c, record, "yx", matrix.yx);
        }
        if (r == FVM_OK)
        {
            r = numeric(c, record, "xy", matrix.xy);
        }
        if (r == FVM_OK)
        {
            r = numeric(c, record, "yy", matrix.yy);
        }
        if (r == FVM_OK)
        {
            r = numeric(c, record, "x0", matrix.x0);
        }
        if (r == FVM_OK)
        {
            r = numeric(c, record, "y0", matrix.y0);
        }
        if (r == FVM_OK)
        {
            r = apply_matrix(o, matrix);
        }
        if (r != FVM_OK)
        {
            return r;
        }
    }
    if (placement->properties.find("color") != placement->properties.end())
    {
        FVM_Object *color = 0;
        r = private_object(placement, "color", color);
        if (r != FVM_OK)
        {
            return r;
        }
        double alpha = 1;
        r = numeric(c, color, "am", alpha);
        if (r != FVM_OK)
        {
            return r;
        }
        /* [GC:] Retain the immutable color record; alpha remains a mutable display property. */
        data->properties["swf_color"] = object(color);
        o->properties["_alpha"] = number(alpha * 100);
    }
    r = fvm_movieclip_apply_effects(data, placement);
    if (r != FVM_OK)
    {
        return r;
    }
    if (placement->properties.find("clip_depth") != placement->properties.end())
    {
        unsigned long end;
        r = integer_field(placement, "clip_depth", FVM_MOVIECLIP_MAX_AUTHORED_DEPTH, end);
        if (r != FVM_OK)
        {
            return r;
        }
        if (end)
        {
            data->properties["clip_depth"] = number(end);
        }
        else
        {
            data->properties.erase("clip_depth");
        }
    }
    if (placement->properties.find("ratio") != placement->properties.end())
    {
        data->properties["ratio"] = placement->properties["ratio"];
    }
    const fvm_movieclip_storage::Properties::const_iterator tab = placement->properties.find("swf_tab_index");
    if (tab != placement->properties.end())
    {
        r = fvm_movieclip_apply_tab_index(o, tab->second);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    /* EN: AS3 authored text is a named TextField even though its art is static.
     * RU: Авторский текст AS3 имеет имя TextField при статичной графике. */
    const bool named_avm2_text = c->avm2_domains && fvm_movieclip_text_field(o);
    if ((!static_art(o) || named_avm2_text) && placement->properties.find("name") != placement->properties.end())
    {
        FVM_Value name = placement->properties["name"];
        if (name.type != FVM_VALUE_STRING || std::memchr(name.string, 0, fvm_string_size(name)))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (c->avm2_domains)
        {
            fvm_avm2::note_timeline_name(*data, name);
        }
        FVM_Value old_name;
        r = field(o, "_name", old_name);
        if (r != FVM_OK)
        {
            return r;
        }
        FVM_Object *p = parent(o);
        fvm_detail::map<fvm_detail::string, FVM_Value> properties = o->properties;
        properties["_name"] = name;
        if (p)
        { /* [GC:] Stage bindings before publishing; names reference the same live child. */
            fvm_detail::map<fvm_detail::string, FVM_Value> bindings = p->properties;
            if (old_name.type == FVM_VALUE_STRING)
            {


                /* Match the entire previous name, including embedded NUL bytes. */
                fvm_detail::string binding(old_name.string, fvm_string_size(old_name));
                fvm_detail::map<fvm_detail::string, FVM_Value>::iterator old = bindings.find(binding);
                if (old != bindings.end() && old->second.type == FVM_VALUE_OBJECT && old->second.object == o)
                {
                    bindings.erase(binding);
                }
            }
            bindings[name.string] = object(o);
            p->properties.swap(bindings);
        }
        o->properties.swap(properties);
    }
    r = fvm_movieclip_update_morph(c, data);
    return r == FVM_OK ? fvm_movieclip_update_video(c, o, data) : r;
}


/* Instantiate one timeline symbol, publish its pose/identity, then invoke the selected class. */
FVM_Result fvm_movieclip_scene_insert(FVM_Context *c, FVM_Object *p, FVM_Object *placement, FVM_Object **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    if (!c || !p || p->owner != c || !placement || placement->owner != c)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *pd = 0, *library = 0, *symbol = 0, *frames = 0;
    FVM_Result r = state(p, pd);
    if (r == FVM_OK)
    {
        r = private_object(pd, "library", library);
    }
    if (r == FVM_OK)
    {
        r = private_object(placement, "symbol", symbol);
    }
    FVM_Value origin;
    if (r == FVM_OK)
    {
        r = prepare_symbol_library(c, symbol, library, origin);
    }
    if (r == FVM_OK)
    {
        r = private_object(symbol, "frames", frames);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    unsigned long total = 0, depth = 0, token = 0;
    r = integer_field(symbol, "total", FVM_MOVIECLIP_MAX_FRAMES, total);
    if (r == FVM_OK)
    {
        r = integer_field(placement, "depth", FVM_MOVIECLIP_MAX_AUTHORED_DEPTH, depth);
    }
    if (r == FVM_OK)
    {
        r = integer_field(placement, "token", 0xffffffffUL, token);
    }
    const bool avm2 = c->avm2_domains && (!total || !depth) && fvm_avm2_bound_domain(library);
    if (r == FVM_OK && !total && avm2)
    {
        /* EN: An empty AVM2 sprite presents one blank frame when instantiated.
         * RU: У экземпляра пустого спрайта AVM2 есть один пустой кадр. */
        total = 1;
    }
    if (r != FVM_OK || !total || (!depth && !avm2) || !token)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *proto = 0, *constructor = 0;
    r = private_object(library, "prototype", proto);
    if (r != FVM_OK)
    {
        return r;
    }
    FVM_Value linkage;
    const bool video = fvm_video_symbol(symbol);
    const bool art = shape_symbol(symbol) && !video;
    const bool authored_text = symbol->properties.find("edit_text") != symbol->properties.end();
    const bool probe = pd->properties.find("button_probe") != pd->properties.end();
    bool exported = !art && !video && !authored_text && !probe &&
        symbol->properties.find("button_actions") == symbol->properties.end() &&
        symbol->properties.find("linkage") != symbol->properties.end();
    if (exported)
    {
        r = field(symbol, "linkage", linkage);
        if (r != FVM_OK || linkage.type != FVM_VALUE_STRING)
        {
            return FVM_INVALID_ARGUMENT;
        }
        r = fvm_movieclip_sprite_class(c, library, linkage.string, proto, constructor);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    FVM_Value name;
    if (art)
    {
        fvm_value_string(&name, "");
    }
    else if (placement->properties.find("name") != placement->properties.end())
    {
        r = field(placement, "name", name);
        if (r != FVM_OK || name.type != FVM_VALUE_STRING)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    else
    {
        char generated[32];
        std::sprintf(generated, "instance%lu", token);
        FVM_Object *holder = 0;
        r = fvm_object_create(c, &holder);
        if (r != FVM_OK)
        {
            return r;
        }
        fvm_value_string(&name, generated);
        r = fvm_object_set(c, holder, "name", &name);
        if (r == FVM_OK)
        {
            r = field(holder, "name", name);
        }
        if (r != FVM_OK)
        {
            return r;
        }
    }
    FVM_Object *child = 0;
    r = make(c, name.string, (unsigned int)total, art ? 0 : proto, &child);
    if (r == FVM_OK)
    {
        r = fvm_movieclip_copy_symbol_frames(child, frames);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    FVM_Object *data = child->resource_result.object;
    data->properties["library"] = object(library);
    if (origin.type == FVM_VALUE_STRING)
    {
        data->properties["source_base"] = origin;
    }
    data->properties["scene_symbol"] = object(symbol);
    data->properties["scene_token"] = number(token);
    if (probe)
    {
        data->properties["button_probe"] = number(1);
    }
    fvm_movieclip_init_button(child, data, symbol);
    if (art || video)
    {
        FVM_Object *paths = 0;
        r = private_object(symbol, "paths", paths);
        if (r != FVM_OK)
        {
            return r;
        }
        /* [GC:] Static nodes retain immutable contours through their source definition. */
        data->properties["paths"] = object(paths);
        data->properties["playing"] = number(0);
        if (art)
        {
            data->properties["static_art"] = number(1);
        }
        else
        {
            r = fvm_video_bind(child);
            if (r != FVM_OK)
            {
                return r;
            }
        }
    }
    if (authored_text)
    {
        r = fvm_movieclip_attach_authored_text(c, symbol, data);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    if (FVM_Object *field = fvm_movieclip_text_field(child))
    {
        field->properties["_text_owner"] = object(child);
    }
    if (exported)
    {
        r = fvm_object_set(c, data, "linkage", &linkage);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    r = fvm_movieclip_scene_update(c, child, placement);
    if (r == FVM_OK)
    {
        r = publish_child(c, p, child, name.string, (long)depth - FVM_MOVIECLIP_SWF_DEPTH_OFFSET);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    FVM_Value value;
    r = finish_instance(c, child, constructor, 0, &value);
    if (r == FVM_OK)
    {
        *out = child;
    }
    return r;
}


/* Replace static art in place; a MovieClip retains its original character and timeline. */
FVM_Result fvm_movieclip_scene_replace(FVM_Context *c, FVM_Object *o, FVM_Object *placement)
{
    if (!c || !o || o->owner != c || !placement || placement->owner != c)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (static_art(o))
    {
        FVM_Object *symbol = 0, *paths = 0;
        FVM_Result r = private_object(placement, "symbol", symbol);
        if (r != FVM_OK)
        {
            return r;
        }
        if (shape_symbol(symbol) && !fvm_video_symbol(symbol))
        {
            r = private_object(symbol, "paths", paths);
            if (r != FVM_OK)
            {
                return r;
            }
            FVM_Value token;
            r = field(placement, "token", token);
            if (r != FVM_OK)
            {
                return r;
            }
            FVM_Object *data = o->resource_result.object;
            /* [GC:] Stage the resource edges before publishing the replacement geometry. */
            fvm_detail::map<fvm_detail::string, FVM_Value> next = data->properties;
            /* [GC:] Adopt the new immutable path collection while retaining display identity. */
            next["paths"] = object(paths);
            /* [GC:] Keep the new definition reachable for later rewind and graph transport. */
            next["scene_symbol"] = object(symbol);
            next["scene_token"] = token;
            next.erase("morph_applied_ratio");
            next.erase("swf_video_surface");
            fvm_movieclip_reset_video(o);
            data->properties.swap(next);
        }
    }
    return fvm_movieclip_scene_update(c, o, placement);
}


/* Read intrinsic fields independently from replaceable named property accessors. */
FVM_Result fvm_movieclip_get_action_property(FVM_Context *c, FVM_Object *clip, unsigned int index, FVM_Value *out)
{
    if (!c || !clip || clip->owner != c || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *data = 0;
    FVM_Result status = state(clip, data);
    if (status != FVM_OK)
    {
        return status;
    }
    if (index == FVM_AVM1_PROPERTY_XMOUSE || index == FVM_AVM1_PROPERTY_YMOUSE)
    {
        FVM_Value x, y;
        status = fvm_exec_clip_pointer(c, clip, &x, &y);
        if (status == FVM_OK)
        {
            *out = index == FVM_AVM1_PROPERTY_XMOUSE ? x : y;
        }
        return status;
    }
    if (index == FVM_AVM1_PROPERTY_WIDTH || index == FVM_AVM1_PROPERTY_HEIGHT)
    {
        FVM_PathBounds extent;
        std::memset(&extent, 0, sizeof(extent));
        bool any = false;
        status = bounds(c, clip, identity(), true, extent, any, 0, true);
        if (status != FVM_OK)
        {
            return status;
        }
        fvm_value_number(out,
                         index == FVM_AVM1_PROPERTY_WIDTH ? extent.x_max - extent.x_min : extent.y_max - extent.y_min);
        return FVM_OK;
    }
    if (index == FVM_AVM1_PROPERTY_HIGH_QUALITY || index == FVM_AVM1_PROPERTY_QUALITY)
    {
        return fvm_movieclip_quality_read(c, index == FVM_AVM1_PROPERTY_HIGH_QUALITY, out);
    }
    if (index == FVM_AVM1_PROPERTY_URL)
    {
        return fvm_movieclip_url_read(c, clip, out);
    }
    if (index == FVM_AVM1_PROPERTY_FOCUS_RECT || index == FVM_AVM1_PROPERTY_SOUND_BUFFER_TIME)
    {
        return fvm_movieclip_legacy_option_read(c, clip, index, out);
    }
    if (index > FVM_AVM1_PROPERTY_NAME)
    {
        return FVM_UNSUPPORTED;
    }
    if (index == FVM_AVM1_PROPERTY_TARGET)
    {
        return display_path(c, clip, out, true);
    }
    if (index == FVM_AVM1_PROPERTY_CURRENT_FRAME || index == FVM_AVM1_PROPERTY_TOTAL_FRAMES ||
        index == FVM_AVM1_PROPERTY_FRAMES_LOADED)
    {
        unsigned long value = 0;
        status = integer_field(
            data, index == FVM_AVM1_PROPERTY_CURRENT_FRAME ? "frame" : "total", FVM_MOVIECLIP_MAX_FRAMES, value);
        if (status != FVM_OK || !value)
        {
            return FVM_INVALID_ARGUMENT;
        }
        fvm_value_number(out, value);
        return FVM_OK;
    }
    const char *names[] = {
        "_x", "_y", "_xscale", "_yscale", "", "", "_alpha", "_visible", "", "", "_rotation", "", "", "_name"};
    FVM_Value value;
    status = field(clip, names[index], value);
    if (status != FVM_OK)
    {
        return status;
    }
    if (index == FVM_AVM1_PROPERTY_NAME)
    {
        if (value.type != FVM_VALUE_STRING)
        {
            return FVM_INVALID_ARGUMENT;
        }
        *out = value;
    }
    else
    {
        if (value.type != FVM_VALUE_NUMBER && !(index == FVM_AVM1_PROPERTY_VISIBLE && value.type == FVM_VALUE_BOOLEAN))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (index == FVM_AVM1_PROPERTY_VISIBLE)
        {
            fvm_value_boolean(out, value.type == FVM_VALUE_BOOLEAN ? value.boolean : value.number != 0);
        }
        else
        {
            fvm_value_number(out, value.number);
        }
    }
    return FVM_OK;
}


/* Publish typed display scalars with twip position conversion and normalized rotation. */
FVM_Result
fvm_movieclip_set_action_property(FVM_Context *c, FVM_Object *clip, unsigned int index, const FVM_Value &input)
{
    if (!c || !clip || clip->owner != c || fvm_validate_value(c, &input) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *data = 0;
    FVM_Result status = state(clip, data);
    if (status != FVM_OK)
    {
        return status;
    }
    if (index == FVM_AVM1_PROPERTY_WIDTH || index == FVM_AVM1_PROPERTY_HEIGHT)
    {
        if (input.type != FVM_VALUE_NUMBER)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (input.number != input.number)
        {
            return FVM_OK;
        }
        return resize_dimension(c, clip, index == FVM_AVM1_PROPERTY_WIDTH, input.number);
    }
    if (index == FVM_AVM1_PROPERTY_HIGH_QUALITY || index == FVM_AVM1_PROPERTY_QUALITY)
    {
        return fvm_movieclip_quality_write(c, index == FVM_AVM1_PROPERTY_HIGH_QUALITY, input);
    }
    if (index == FVM_AVM1_PROPERTY_URL)
    {
        return FVM_OK; /* Location is read-only; writing never changes provenance. */
    }
    if (index == FVM_AVM1_PROPERTY_FOCUS_RECT || index == FVM_AVM1_PROPERTY_SOUND_BUFFER_TIME)
    {
        return fvm_movieclip_legacy_option_write(c, clip, index, input, true);
    }
    if (index > FVM_AVM1_PROPERTY_NAME)
    {
        return FVM_UNSUPPORTED;
    }
    if (index == FVM_AVM1_PROPERTY_CURRENT_FRAME || index == FVM_AVM1_PROPERTY_TOTAL_FRAMES ||
        index == FVM_AVM1_PROPERTY_TARGET || index == FVM_AVM1_PROPERTY_FRAMES_LOADED)
    {
        return FVM_OK;
    }
    const char *names[] = {
        "_x", "_y", "_xscale", "_yscale", "", "", "_alpha", "_visible", "", "", "_rotation", "", "", "_name"};
    FVM_Value value = input;
    if (index == FVM_AVM1_PROPERTY_NAME)
    {
        if (value.type != FVM_VALUE_STRING)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    else
    {
        if (value.type != FVM_VALUE_NUMBER)
        {
            return FVM_INVALID_ARGUMENT;
        }
        double number = value.number;
        if (number != number)
        {
            return FVM_OK;
        }
        if (index <= FVM_AVM1_PROPERTY_Y)
        {
            double twips = number * FVM_MOVIECLIP_TWIPS_PER_PIXEL;
            if (number == std::numeric_limits<double>::infinity() || number == -std::numeric_limits<double>::infinity())
            {
                twips = FVM_INT32_MIN_NUMBER;
            }
            if (twips >= FVM_INT32_MAX_NUMBER)
            {
                twips = FVM_INT32_MAX_NUMBER;
            }
            else if (twips <= FVM_INT32_MIN_NUMBER)
            {
                twips = FVM_INT32_MIN_NUMBER;
            }
            else
            {
                twips = twips < 0 ? std::ceil(twips) : std::floor(twips);
            }
            number = twips / FVM_MOVIECLIP_TWIPS_PER_PIXEL;
        }
        else if (number == std::numeric_limits<double>::infinity() ||
                 number == -std::numeric_limits<double>::infinity())
        {
            return FVM_UNSUPPORTED;
        }
        if (index == FVM_AVM1_PROPERTY_VISIBLE)
        {
            number = number != 0 ? 1 : 0;
        }
        else if (index == FVM_AVM1_PROPERTY_ROTATION)
        {
            number = std::fmod(number, FVM_MOVIECLIP_DEGREES_PER_TURN);
            if (number < -FVM_MOVIECLIP_DEGREES_PER_HALF_TURN)
            {
                number += FVM_MOVIECLIP_DEGREES_PER_TURN;
            }
            else if (number > FVM_MOVIECLIP_DEGREES_PER_HALF_TURN)
            {
                number -= FVM_MOVIECLIP_DEGREES_PER_TURN;
            }
        }
        fvm_value_number(&value, number);
    }
    try
    { /* [GC:] Adopt the already-rooted converted value before request roots are released. */
        clip->properties[names[index]] = value;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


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


/* [GC:] Internal empty content bypasses replaceable globals/prototypes and native script calls.
 * The caller supplies the collection barrier and catches allocation failures. */
FVM_Result fvm_movieclip_empty_content(FVM_Context *c, FVM_Object **out)
{
    return make(c, "", FVM_MOVIECLIP_DEFAULT_FRAMES, 0, out);
}


/* [GC:] Build native bitmap drawing without replaceable class constructors or method lookup.
 * Caller owns the collection barrier and publishes only the completed private content graph. */
FVM_Result
fvm_movieclip_image_content(FVM_Context *c, const FVM_Value &bitmap, unsigned width, unsigned height, FVM_Object **out)
{
    FVM_Result r = fvm_movieclip_empty_content(c, out);
    if (r != FVM_OK)
    {
        return r;
    }
    FVM_Value fill[4], result;
    fill[0] = bitmap;
    fvm_value_undefined(fill + 1);
    fvm_value_boolean(fill + 2, 0);
    fvm_value_boolean(fill + 3, 0);
    r = fvm_movieclip_bitmap_begin(c, *out, 4, fill, &result, 0);
    if (r != FVM_OK)
    {
        return r;
    }
    const double vertices[] = {0, 0, (double)width, 0, (double)width, (double)height, 0, (double)height, 0, 0};
    for (unsigned i = 0; i < sizeof(vertices) / sizeof(vertices[0]); i += 2)
    {
        FVM_Value vertex[2];
        fvm_value_number(vertex, vertices[i]);
        fvm_value_number(vertex + 1, vertices[i + 1]);
        r = drawing(c, *out, 2, vertex, &result, i ? FVM_PATH_LINE : FVM_PATH_MOVE);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    return end_fill(c, *out, 0, 0, &result, 0);
}


/* [GC:] EN/RU: See movieclip_construction.hpp. / См. movieclip_construction.hpp. */
FVM_Result fvm_movieclip_make_intrinsic(FVM_Context *context, const char *name, unsigned int frames,
                                       FVM_Object *prototype, FVM_Object **out)
{
    return make(context, name, frames, prototype, out);
}


/* Create movieclip. */
extern "C" FVM_Result fvm_movieclip_create(FVM_Context *c, const char *name, unsigned int frames, FVM_Object **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    if (!c || !name)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_Value klass;
        FVM_Result r = fvm_get_global(c, "MovieClip", &klass);
        if (r != FVM_OK)
        {
            return r;
        }
        if (klass.type != FVM_VALUE_OBJECT)
        {
            return FVM_UNSUPPORTED;
        }
        FVM_Value proto;
        r = fvm_object_get(c, klass.object, "prototype", &proto);
        if (r != FVM_OK)
        {
            return r;
        }
        if (proto.type != FVM_VALUE_OBJECT)
        {
            return FVM_INVALID_ARGUMENT;
        }
        return make(c, name, frames, proto.object, out);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* Return a clip's local pixel-space affine transform, including authored shear. */
extern "C" FVM_Result fvm_movieclip_get_matrix(FVM_Context *c, FVM_Object *o, FVM_Affine *out)
{
    if (!c || !o || o->owner != c || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {


        /* [GC:] Property conversions may invoke script; protect the receiver during the query. */
        FVM_NativeCallGuard guard(c);
        FVM_Affine value;
        FVM_Result r = local_matrix(c, o, value);
        if (r == FVM_OK)
        {
            *out = value;
        }
        return r;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* Set a finite local affine transform atomically across public and private display state. */
extern "C" FVM_Result fvm_movieclip_set_matrix(FVM_Context *c, FVM_Object *o, const FVM_Affine *value)
{
    if (!c || !o || o->owner != c || !value)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {


        /* [GC:] Retain the receiver and staged maps until the complete transform is published. */
        FVM_NativeCallGuard guard(c);
        return apply_matrix(o, *value);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* Query a clip's accumulated matrix under a barrier protecting display-list references. */
FVM_Result fvm_transform_scene_matrix(FVM_Context *c, FVM_Object *o, FVM_Affine *out)
{
    if (!c || !o || o->owner != c || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }


    /* [GC:] Protect the parent graph while public coordinate conversions execute. */
    FVM_NativeCallGuard guard(c);
    return matrix(c, o, *out);
}


/* Query local or inherited color terms in the same order used by subtree rendering. */
FVM_Result fvm_transform_scene_color(FVM_Context *c, FVM_Object *o, bool world, double *out)
{
    if (!c || !o || o->owner != c || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }


    /* [GC:] Retain display/color records while getters and parent traversal can execute. */
    FVM_NativeCallGuard guard(c);
    FVM_Object *data = 0;
    FVM_Result r = state(o, data);
    ColorAffine inherited, result;
    if (r == FVM_OK && world)
    {
        r = ancestor_color(c, o, inherited);
    }
    if (r == FVM_OK)
    {
        r = display_color(c, o, data, inherited, result);
    }
    if (r == FVM_OK)
    {
        for (unsigned int i = 0; i < 4; ++i)
        {
            out[i] = result.multiply[i];
            out[i + 4] = result.add[i];
        }
    }
    return r;
}


/* Publish copied RGBA terms and _alpha together, preserving old state on allocation failure. */
FVM_Result fvm_transform_scene_set_color(FVM_Context *c, FVM_Object *o, const double *values)
{
    if (!c || !o || o->owner != c || !values)
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (unsigned int i = 0; i < 8; ++i)
    {
        if (values[i] != values[i] || std::fabs(values[i]) > DBL_MAX ||
            (i == 3 && std::fabs(values[i]) > DBL_MAX / 100))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }


    /* [GC:] Protect unpublished color records and both staged property maps. */
    FVM_NativeCallGuard guard(c);
    FVM_Object *data = 0, *record = 0;
    FVM_Result r = state(o, data);
    if (r == FVM_OK)
    {
        /* [GC:] Allocate independent numeric storage instead of retaining the source
         * ColorTransform. */
        r = fvm_object_create(c, &record);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    const char *names[] = {"rm", "gm", "bm", "am", "ra", "ga", "ba", "aa"};
    for (unsigned int i = 0; i < 8; ++i)
    {
        record->properties[names[i]] = number(values[i]);
    }
    /* [GC:] Stage public properties and preserve every existing managed edge. */
    fvm_detail::map<fvm_detail::string, FVM_Value> properties = o->properties;
    /* [GC:] Stage private display properties before publishing the new color edge. */
    fvm_detail::map<fvm_detail::string, FVM_Value> private_state = data->properties;
    properties["_alpha"] = number(values[3] * 100);
    /* [GC:] The staged private map retains the independent color record. */
    private_state["swf_color"] = object(record);
    /* [GC:] Commit both complete maps using nonallocating swaps. */
    o->properties.swap(properties);
    /* [GC:] Publish the matching private color graph after the corresponding numeric properties. */
    data->properties.swap(private_state);
    return FVM_OK;
}


/* Query world-space stroked vector bounds without requiring an invertible display matrix. */
FVM_Result fvm_transform_scene_bounds(FVM_Context *c, FVM_Object *o, FVM_PathBounds *out)
{
    if (!c || !o || o->owner != c || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }


    /* [GC:] Protect child/path records during recursive bounds computation. */
    FVM_NativeCallGuard guard(c);
    FVM_PathBounds result;
    std::memset(&result, 0, sizeof(result));
    bool any = false;
    FVM_Result r = bounds(c, o, identity(), true, result, any, 0);
    if (r == FVM_OK)
    {
        *out = result;
    }
    return r;
}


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


/* Render movieclip. */
/* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
extern "C" FVM_Result fvm_movieclip_render(
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_Context *c,
    FVM_Object *o,
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_RasterSurface *surface)
/* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
{ /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (!c || !o || o->owner != c || !surface)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return FVM_INVALID_ARGUMENT;
    }
    /* [GC:] Сохраняем корректное состояние сборщика при исключениях. */
    try
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    {


        /* [GC:] Защищаем время выполнения нативного обработчика от повторного входа в сборщик. */
        FVM_NativeCallGuard guard(c);
        /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        FVM_Object *scene = fvm_avm2::presented_scene(c, o);
        ColorAffine root_color;
        FVM_Result r = ancestor_color(c, scene, root_color);
        if (r == FVM_OK)
        {
            r = render(c, scene, surface, root_color, 0);
        }
        return r == FVM_OK ? fvm_redraw_outline(*c, o, *surface) : r;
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


/* Present through a host view while retaining ordinary root visibility, pose and color.
 * [GC:] Copy host matrix before rendering getters; no script-visible transform is modified. */
extern "C" FVM_Result
fvm_movieclip_render_view(FVM_Context *c, FVM_Object *clip, FVM_RasterSurface *surface, const FVM_Affine *view)
{
    if (!c || !clip || clip->owner != c || !surface || !view || c->destroying || c->gc_collecting || c->gc_releasing)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const double values[FVM_MOVIECLIP_VIEW_COMPONENTS] = {view->xx, view->yx, view->xy, view->yy, view->x0, view->y0};
    for (unsigned int i = 0; i < FVM_MOVIECLIP_VIEW_COMPONENTS; ++i)
    {
        if (values[i] != values[i] || values[i] > DBL_MAX || values[i] < -DBL_MAX)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    FVM_Affine viewport = *view;
    try
    {


        FVM_NativeCallGuard guard(c);
        fvm_detail::vector<FVM_Object *> roots;
        fvm_movieclip_levels::snapshot(c, clip, roots);
        FVM_Result result = FVM_OK;
        for (size_t i = 0; i <= roots.size() && result == FVM_OK; ++i)
        {
            FVM_Object *layer = i ? roots[i - 1] : fvm_avm2::presented_scene(c, clip);
            ColorAffine root_color;
            result = ancestor_color(c, layer, root_color);
            if (result == FVM_OK)
            {
                result = render(c, layer, surface, root_color, 0, 0, 0, &viewport);
            }
        }
        return result == FVM_OK ? fvm_redraw_outline(*c, clip, *surface) : result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


#include "movieclip_host_layers_entry.inc"

/* EN: Capture the provided viewport. Debug recording includes the other SWF
 * levels and copies paint ranges for individual clips.
 * RU: Записать указанную область. Отладочная запись включает уровни SWF
 * и сохраняет диапазоны отдельных клипов. */
static FVM_Result capture_raster(FVM_Context *c, FVM_Object *clip, const FVM_Affine *view,
    unsigned width, unsigned height, FVM_RasterColor background, FVM_MovieRaster **out, bool debug, bool focused = false)
{
    if (!c || !clip || clip->owner != c || !view || !out || !width || !height ||
        width > 4096 || height > 4096 || c->destroying || c->gc_collecting || c->gc_releasing)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_MovieRaster *recording = fvm_movie_raster_create(width, height, background);
    if (!recording)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_Result result = FVM_OK;
    try
    {
        FVM_NativeCallGuard guard(c);
        FVM_RasterSurface extent = {0, width, height, (size_t)width * 4};
        fvm_detail::vector<FVM_Object *> levels;
        if (debug)
        {
            fvm_movie_raster_enable_debug(recording);
            if (!focused)
            {
                fvm_movieclip_levels::snapshot(c, clip, levels);
            }
        }
        for (size_t i = 0; i <= levels.size() && result == FVM_OK; ++i)
        {
            FVM_Object *layer = i ? levels[i - 1] : focused ? clip : fvm_avm2::presented_scene(c, clip);
            ColorAffine root_color;
            if (focused)
            {
                const FVM_Affine base = identity();
                /* Depth one preserves the selected clip's own transform, color and visibility. */
                result = render(c, layer, &extent, root_color, 1, &base, 0, view, 0, 0, recording);
            }
            else
            {
                result = ancestor_color(c, layer, root_color);
                if (result == FVM_OK)
                {
                    result = render(c, layer, &extent, root_color, 0, 0, 0, view, 0, 0, recording);
                }
            }
        }
        if (result == FVM_OK && !focused)
        {
            result = fvm_redraw_outline(*c, clip, extent, recording);
        }
    }
    catch (const std::bad_alloc &)
    {
        result = FVM_OUT_OF_MEMORY;
    }
    if (result != FVM_OK)
    {
        fvm_movie_raster_destroy(recording);
        return result;
    }
    *out = recording;
    return FVM_OK;
}


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" FVM_Result fvm_movie_raster_capture(FVM_Context *c, FVM_Object *clip, const FVM_Affine *view,
    unsigned width, unsigned height, FVM_RasterColor background, FVM_MovieRaster **out)
{
    return capture_raster(c, clip, view, width, height, background, out, false);
}


/* EN/RU: See movie_raster_debug.hpp. / См. movie_raster_debug.hpp. */
FVM_Result fvm_movie_raster_capture_debug(FVM_Context *c, FVM_Object *clip, const FVM_Affine *view,
    unsigned width, unsigned height, FVM_RasterColor background, FVM_MovieRaster **out)
{
    return capture_raster(c, clip, view, width, height, background, out, true);
}


#include "movieclip_debug_focus.inc"


/* Capture native solid contours through the same protected traversal as rendering.
 * All callback state is call-local, so nested captures cannot redirect another job. */
extern "C" FVM_Result fvm_movieclip_capture_paths(
    FVM_Context *c, FVM_Object *clip, const FVM_Affine *view, FVM_MoviePathSink sink, void *userdata)
{
    if (!c || !clip || clip->owner != c || !view || !sink || c->destroying || c->gc_collecting || c->gc_releasing)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (c->stage_quality == FVM_STAGE_QUALITY_LOW)
    {
        return FVM_UNSUPPORTED;
    }
    const double values[FVM_MOVIECLIP_VIEW_COMPONENTS] = {view->xx, view->yx, view->xy, view->yy, view->x0, view->y0};
    for (unsigned int i = 0; i < FVM_MOVIECLIP_VIEW_COMPONENTS; ++i)
    {
        if (values[i] != values[i] || values[i] > DBL_MAX || values[i] < -DBL_MAX)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    const FVM_Affine viewport = *view;
    try
    {


        FVM_NativeCallGuard guard(c);
        ColorAffine root_color;
        FVM_Result result = ancestor_color(c, clip, root_color);
        return result == FVM_OK ? render(c, clip, 0, root_color, 0, 0, 0, &viewport, sink, userdata) : result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] Render source-library geometry while ignoring the root clip's on-stage pose/color. */
FVM_Result fvm_movieclip_render_bitmap(FVM_Context *c,
                                       FVM_Object *clip,
                                       FVM_RasterSurface *surface,
                                       const FVM_Affine &matrix,
                                       const double *multipliers,
                                       const double *offsets,
                                       FVM_RasterSurface *coverage)
{
    if (!c || !clip || clip->owner != c || !surface || !multipliers || !offsets)
    {
        return FVM_INVALID_ARGUMENT;
    }


    /* [GC:] The caller retains source and destination while script getters inspect child poses. */
    FVM_NativeCallGuard guard(c);
    ColorAffine color;
    for (unsigned i = 0; i < 4; ++i)
    {
        color.multiply[i] = multipliers[i];
        color.add[i] = offsets[i];
    }
    return render(c, clip, surface, color, 0, &matrix, coverage);
}


/* Build constructor and prototype for movieclip. */
/* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
FVM_Result
/* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
fvm_movieclip_stage(FVM_Context *c,
                    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                    fvm_detail::map<fvm_detail::string, FVM_Value> &globals,
                    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                    fvm_detail::map<fvm_detail::string, FVM_NativeEntry> &constructors)
/* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
{

    /* Initialization / Инициализация локального состояния. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_Object *klass = 0, *proto = 0;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_Result r = fvm_object_create(c, &klass);
    /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (r != FVM_OK)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return r;
    }
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    r = make(c, "", FVM_MOVIECLIP_DEFAULT_FRAMES, 0, &proto);
    /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (r != FVM_OK)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return r;
    }
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    /* [GC:] The marker belongs to retained private state and survives graph transport. */
    FVM_Value prototype_marker;
    fvm_value_boolean(&prototype_marker, true);
    proto->resource_result.object->properties[FVM_MOVIECLIP_CLASS_PROTOTYPE_KEY] = prototype_marker;
    klass->resource_kind = CLIP_CLASS;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_Value v = object(klass);

    /* Quality accessors share context state, including after graph transport. */
    FVM_AccessorEntry quality, highquality;
    quality.getter = fvm_movieclip_quality_get;
    quality.setter = fvm_movieclip_quality_set;
    highquality.getter = fvm_movieclip_highquality_get;
    highquality.setter = fvm_movieclip_highquality_set;
    proto->accessors["_quality"] = quality;
    proto->accessors["_highquality"] = highquality;
    proto->attributes["_quality"] = FVM_PROPERTY_DONT_ENUM | FVM_PROPERTY_DONT_DELETE;
    proto->attributes["_highquality"] = FVM_PROPERTY_DONT_ENUM | FVM_PROPERTY_DONT_DELETE;
    fvm_movieclip_bind_legacy_options(proto);

    /* Location is a readonly view of private source provenance, never an own URL scalar. */
    FVM_AccessorEntry url;
    url.getter = fvm_movieclip_url_get;
    proto->accessors["_url"] = url;
    proto->attributes["_url"] = FVM_PROPERTY_DONT_ENUM | FVM_PROPERTY_DONT_DELETE;

    /* Named dimensions reuse intrinsic geometry; they do not create stale own scalar fields. */
    FVM_AccessorEntry width, height;
    width.getter = fvm_movieclip_width_get;
    width.setter = fvm_movieclip_width_set;
    height.getter = fvm_movieclip_height_get;
    height.setter = fvm_movieclip_height_set;
    proto->accessors["_width"] = width;
    proto->accessors["_height"] = height;
    proto->attributes["_width"] = FVM_PROPERTY_DONT_ENUM | FVM_PROPERTY_DONT_DELETE;
    proto->attributes["_height"] = FVM_PROPERTY_DONT_ENUM | FVM_PROPERTY_DONT_DELETE;

    FVM_AccessorEntry scale_grid;
    scale_grid.getter = scale_grid_get;
    scale_grid.setter = scale_grid_set;
    proto->accessors["scale9Grid"] = scale_grid;
    proto->attributes["scale9Grid"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_MOVIECLIP_SCALE_GRID_VERSION_ATTRIBUTE;
    fvm_movieclip_bind_blend_mode(proto);

    /* _lockroot is a nonenumerable, nondeletable instance property, independent of _parent. */
    FVM_AccessorEntry lockroot;
    lockroot.getter = fvm_movieclip_lockroot_get;
    lockroot.setter = fvm_movieclip_lockroot_set;
    proto->accessors["_lockroot"] = lockroot;
    proto->attributes["_lockroot"] = FVM_PROPERTY_DONT_ENUM | FVM_PROPERTY_DONT_DELETE;
    FVM_AccessorEntry mouse_x, mouse_y;
    mouse_x.getter = fvm_movieclip_xmouse_get;
    mouse_y.getter = fvm_movieclip_ymouse_get;
    proto->accessors["_xmouse"] = mouse_x;
    proto->accessors["_ymouse"] = mouse_y;
    proto->attributes["_xmouse"] = FVM_PROPERTY_DONT_ENUM | FVM_PROPERTY_DONT_DELETE;
    proto->attributes["_ymouse"] = FVM_PROPERTY_DONT_ENUM | FVM_PROPERTY_DONT_DELETE;

    /* Computation / Вычисление и обновление состояния. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    globals["MovieClip"] = v;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    proto->properties["constructor"] = v;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    klass->properties["prototype"] = object(proto);
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_NativeEntry e;
    /* [GC:] Обходим корни, ссылки или записи кучи в этой фазе сборки. */
    for (size_t i = 0; i < sizeof(methods) / sizeof(methods[0]); ++i)
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        e.callback = methods[i].callback;
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        proto->methods[methods[i].name] = e;
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    }

    /* Initialization / Инициализация локального состояния. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    /* Keep new query methods nonenumerable and gate availability with stored version attributes.
     * Appending callbacks above preserves every previously serialized method identity. */
    proto->attributes["getBytesLoaded"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_MOVIECLIP_BYTES_VERSION_ATTRIBUTE;
    proto->attributes["getBytesTotal"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_MOVIECLIP_BYTES_VERSION_ATTRIBUTE;
    proto->attributes["getSWFVersion"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_MOVIECLIP_SWF_VERSION_ATTRIBUTE;
    /* The appended method retains every existing callback ID and is visible from SWF8. */
    proto->attributes["lineGradientStyle"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_MOVIECLIP_LINE_GRADIENT_VERSION_ATTRIBUTE;
    proto->attributes["setMask"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_MOVIECLIP_SET_MASK_VERSION_ATTRIBUTE;

    const char *keys[] = {/* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                          "_parent",
                          "_root",
                          "_currentframe",
                          /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                          "_totalframes",
                          "_framesloaded",
                          "_target"};
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_NativeFunction getters[] = {parent_get, root_get, frame_get, total_get, total_get, target};
    /* [GC:] Обходим корни, ссылки или записи кучи в этой фазе сборки. */
    for (unsigned int i = 0; i < 6; ++i)
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        FVM_AccessorEntry a;
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        a.getter = getters[i];
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        proto->accessors[keys[i]] = a;
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        proto->attributes[keys[i]] = FVM_PROPERTY_DONT_ENUM | FVM_PROPERTY_DONT_DELETE;
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    }

    /* Computation / Вычисление и обновление состояния. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    e.callback = constructor;
    /* [GC:] Сохраняем захваченный объект как трассируемый корень нативного обработчика. */
    e.root = klass;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    e.userdata = klass;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    constructors["MovieClip"] = e;
    /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
    return FVM_OK;
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
}


/* Validate movieclip. */
FVM_Result fvm_movieclip_validate(FVM_Context *c)
{
    FVM_Value v;
    return fvm_get_global(c, "MovieClip", &v) == FVM_OK && v.type == FVM_VALUE_OBJECT &&
                   v.object->resource_kind == CLIP_CLASS
               ? FVM_OK
               : FVM_INVALID_ARGUMENT;
}


/* Loaded reads/writes use intrinsic paths; only unloaded host execution exposes these descriptors. */
bool fvm_movieclip_hidden_path_accessor(FVM_Context *c, const FVM_AccessorEntry &entry)
{
    return c->swf_loaded && (entry.getter == parent_get || entry.getter == root_get);
}


/* Read display provenance directly; parentless clips return the existing null sentinel. */
FVM_Result fvm_movieclip_preload_display(FVM_Context *c, FVM_Object *clip, bool want_parent, FVM_Value *out)
{
    if (!c || !clip || clip->owner != c || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return want_parent ? parent_get(c, clip, 0, 0, out, 0) : root_get(c, clip, 0, 0, out, 0);
}


/* Map a native movieclip callback to its stable serialization identifier. */
unsigned long fvm_movieclip_callback_id(FVM_NativeFunction cb)
{
    const unsigned long legacy = fvm_movieclip_legacy_option_callback_id(cb);
    if (legacy)
    {
        return legacy;
    }
    if (cb == constructor)
    {
        return FVM_MOVIECLIP_CALLBACK_CONSTRUCTOR;
    }
    if (cb == parent_get)
    {
        return FVM_MOVIECLIP_CALLBACK_PARENT;
    }
    if (cb == root_get)
    {
        return FVM_MOVIECLIP_CALLBACK_ROOT;
    }
    if (cb == frame_get)
    {
        return FVM_MOVIECLIP_CALLBACK_CURRENT_FRAME;
    }
    if (cb == total_get)
    {
        return FVM_MOVIECLIP_CALLBACK_TOTAL_FRAMES;
    }
    if (cb == target)
    {
        return FVM_MOVIECLIP_CALLBACK_TARGET_PATH;
    }
    if (cb == fvm_movieclip_lockroot_get)
    {
        return FVM_MOVIECLIP_CALLBACK_LOCKROOT_GET;
    }
    if (cb == fvm_movieclip_lockroot_set)
    {
        return FVM_MOVIECLIP_CALLBACK_LOCKROOT_SET;
    }
    if (cb == fvm_movieclip_xmouse_get)
    {
        return FVM_MOVIECLIP_CALLBACK_XMOUSE_GET;
    }
    if (cb == fvm_movieclip_ymouse_get)
    {
        return FVM_MOVIECLIP_CALLBACK_YMOUSE_GET;
    }
    if (cb == fvm_movieclip_quality_get)
    {
        return FVM_MOVIECLIP_CALLBACK_QUALITY_GET;
    }
    if (cb == fvm_movieclip_quality_set)
    {
        return FVM_MOVIECLIP_CALLBACK_QUALITY_SET;
    }
    if (cb == fvm_movieclip_highquality_get)
    {
        return FVM_MOVIECLIP_CALLBACK_HIGHQUALITY_GET;
    }
    if (cb == fvm_movieclip_highquality_set)
    {
        return FVM_MOVIECLIP_CALLBACK_HIGHQUALITY_SET;
    }
    if (cb == fvm_movieclip_url_get)
    {
        return FVM_MOVIECLIP_CALLBACK_URL_GET;
    }
    if (cb == fvm_movieclip_width_get)
    {
        return FVM_MOVIECLIP_CALLBACK_WIDTH_GET;
    }
    if (cb == fvm_movieclip_width_set)
    {
        return FVM_MOVIECLIP_CALLBACK_WIDTH_SET;
    }
    if (cb == fvm_movieclip_height_get)
    {
        return FVM_MOVIECLIP_CALLBACK_HEIGHT_GET;
    }
    if (cb == fvm_movieclip_height_set)
    {
        return FVM_MOVIECLIP_CALLBACK_HEIGHT_SET;
    }
    if (cb == scale_grid_get)
    {
        return FVM_MOVIECLIP_CALLBACK_SCALE_GRID_GET;
    }
    if (cb == scale_grid_set)
    {
        return FVM_MOVIECLIP_CALLBACK_SCALE_GRID_SET;
    }
    for (size_t i = 0; i < sizeof(methods) / sizeof(methods[0]); ++i)
    {
        if (cb == methods[i].callback)
        {
            return FVM_MOVIECLIP_CALLBACK_METHOD_BASE + (unsigned long)i;
        }
    }
    return 0;
}


/* Restore a native movieclip callback from its stable serialization identifier. */
FVM_NativeFunction fvm_movieclip_callback_from_id(unsigned long id)
{
    FVM_NativeFunction legacy = fvm_movieclip_legacy_option_callback_from_id(id);
    if (legacy)
    {
        return legacy;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_CONSTRUCTOR)
    {
        return constructor;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_PARENT)
    {
        return parent_get;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_ROOT)
    {
        return root_get;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_CURRENT_FRAME)
    {
        return frame_get;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_TOTAL_FRAMES)
    {
        return total_get;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_TARGET_PATH)
    {
        return target;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_LOCKROOT_GET)
    {
        return fvm_movieclip_lockroot_get;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_LOCKROOT_SET)
    {
        return fvm_movieclip_lockroot_set;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_XMOUSE_GET)
    {
        return fvm_movieclip_xmouse_get;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_YMOUSE_GET)
    {
        return fvm_movieclip_ymouse_get;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_QUALITY_GET)
    {
        return fvm_movieclip_quality_get;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_QUALITY_SET)
    {
        return fvm_movieclip_quality_set;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_HIGHQUALITY_GET)
    {
        return fvm_movieclip_highquality_get;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_HIGHQUALITY_SET)
    {
        return fvm_movieclip_highquality_set;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_URL_GET)
    {
        return fvm_movieclip_url_get;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_WIDTH_GET)
    {
        return fvm_movieclip_width_get;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_WIDTH_SET)
    {
        return fvm_movieclip_width_set;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_HEIGHT_GET)
    {
        return fvm_movieclip_height_get;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_HEIGHT_SET)
    {
        return fvm_movieclip_height_set;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_SCALE_GRID_GET)
    {
        return scale_grid_get;
    }
    if (id == FVM_MOVIECLIP_CALLBACK_SCALE_GRID_SET)
    {
        return scale_grid_set;
    }
    return id >= FVM_MOVIECLIP_CALLBACK_METHOD_BASE &&
                   id < FVM_MOVIECLIP_CALLBACK_METHOD_BASE + sizeof(methods) / sizeof(methods[0])
               ? methods[id - FVM_MOVIECLIP_CALLBACK_METHOD_BASE].callback
               : 0;
}
