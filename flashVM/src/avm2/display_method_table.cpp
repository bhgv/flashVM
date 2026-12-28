/* Copyright (c) 2026 bhgv
 * EN: Fixed method table and common AVM2 display method admission.
 * RU: Фиксированная таблица и общий допуск методов сцены AVM2.
 */
#include "display_method_table.hpp"
#include "activation.hpp"
#include "builtin_version.hpp"
#include "domain_resource.hpp"
#include "core_members.hpp"
#include "display_list.hpp"
#include "display_geometry.hpp"
#include "fte_line_display.hpp"
#include "host_bindings.hpp"
#include "graphics.hpp"
#include "events.hpp"
#include "text_field.hpp"
#include "timeline.hpp"
#include "loader.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{
namespace display_method_detail
{
const DisplayMethod Methods[] = {
    {"getChildAt", GetAt, IntType, VoidType, false},
    {"getChildIndex", GetIndex, DisplayObjectType, VoidType, false},
    {"getChildByName", GetNamed, StringType, VoidType, false},
    {"contains", Contains, DisplayObjectType, VoidType, false},
    {"getObjectsUnderPoint", GetHits, PointType, VoidType, false},
    {"areInaccessibleObjectsUnderPoint", RestrictedHits, PointType, VoidType, false},
    {"removeChild", Remove, DisplayObjectType, VoidType, true},
    {"removeChildAt", RemoveAt, IntType, VoidType, true},
    {"removeChildren", RemoveRange, IntType, IntType, true},
    {"addChild", AppendChild, DisplayObjectType, VoidType, true},
    {"addChildAt", AddAt, DisplayObjectType, IntType, true},
    {"setChildIndex", SetIndex, DisplayObjectType, IntType, true},
    {"swapChildren", Swap, DisplayObjectType, DisplayObjectType, true},
    {"swapChildrenAt", SwapAt, IntType, IntType, true},
    {"stopAllMovieClips", StopAll, VoidType, VoidType, false}
}; /* Versioned display methods / Версионные методы сцены. */


/* EN: Find a display method by exact counted key.
 * RU: Найти метод списка по точному ключу с известной длиной. */
const DisplayMethod *find_method(const FVM_Value &name)
{
    for (size_t i = 0; i < sizeof(Methods) / sizeof(*Methods); ++i)
    {
        if (core_name(name, Methods[i].name))
        {
            return Methods + i;
        }
    }
    return 0;
}
}
using namespace display_method_detail;

/* EN: Check versioned methods against the calling movie, or the requested
 * profile and passed container version outside a guest activation.
 * RU: Проверить версионные методы по вызывающему фильму либо выбранному
 * профилю и переданной версии контейнера вне кадра гостя. */
static bool method_admitted(const DisplayMethod *method, FVM_Object *clip, unsigned int version)
{
    if (!method || (method->op != RemoveRange && method->op != StopAll))
    {
        return method != 0;
    }
    if (method->op == StopAll && clip && !display_matches(clip, DisplayContainerType))
    {
        return false;
    }
    const FVM_AVM2Movie *caller = clip ?
        fvm_avm2_domain_plan(clip->owner->avm2_calling_movie) : 0;
    const FVM_AVM2ApiProfile level = caller ?
        native_api_level(caller->swf_version, caller->api_profile) :
        native_api_level(version, clip ? clip->owner->avm2_api_profile : FVM_AVM2_API_AUTO);
    return level >= (method->op == StopAll ? FVM_AVM2_API_FP11_8 : FVM_AVM2_API_FP11_0);
}

/* EN/RU: See display_list.hpp. / См. display_list.hpp. */
size_t display_arity(FVM_Object *clip, const FVM_Value &name, unsigned int version)
{
    if (clip && clip->resource_kind == FVM_RESOURCE_AVM2_STAGE &&
        (core_name(name, "invalidate") || core_name(name, "isFocusInaccessible")))
    {
        return 0;
    }
    const DisplayMethod *method = find_method(name);
    if (method_admitted(method, clip, version) && clip && loader_instance(clip->owner, DisplayContainerType, fvm_movieclip_storage::object(clip)))
    {
        return method->first == VoidType ? 0 : method->second == VoidType ? 1 : 2;
    }
    const size_t atoms = fte_atom_arity(clip, name);
    if (atoms != FVM_AVM2_NO_METHOD)
    {
        return atoms;
    }
    const size_t geometry = display_geometry_arity(name, clip, version);
    const size_t field = clip ? text_arity(clip, name) : FVM_AVM2_NO_METHOD;
    return geometry != FVM_AVM2_NO_METHOD ? geometry :
        field != FVM_AVM2_NO_METHOD ? field : timeline_arity(name, display_matches(clip, MovieClipType));
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
bool has_display_method(FVM_Object *clip, const FVM_Value &name, unsigned int version)
{
    return fte_atom_arity(clip, name) != FVM_AVM2_NO_METHOD ||
        method_admitted(find_method(name), clip, version) || display_geometry_arity(name, clip, version) != FVM_AVM2_NO_METHOD ||
        timeline_arity(name, true) != FVM_AVM2_NO_METHOD || dispatcher_method_name(name) ||
        (clip && clip->resource_kind == FVM_RESOURCE_AVM2_STAGE &&
            (core_name(name, "invalidate") || core_name(name, "isFocusInaccessible"))) ||
        (clip && text_arity(clip, name) != FVM_AVM2_NO_METHOD);
}
}
