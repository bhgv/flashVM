/* Copyright (c) 2026 bhgv
 * EN: Fixed method table and common AVM2 display method admission.
 * RU: Фиксированная таблица и общий допуск методов сцены AVM2.
 */
#include "display_method_table.hpp"
#include "activation.hpp"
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
    {"addChild", AppendChild, DisplayObjectType, VoidType, true},
    {"addChildAt", AddAt, DisplayObjectType, IntType, true},
    {"setChildIndex", SetIndex, DisplayObjectType, IntType, true},
    {"swapChildren", Swap, DisplayObjectType, DisplayObjectType, true},
    {"swapChildrenAt", SwapAt, IntType, IntType, true}
}; /* Standard Flash Player 9 containers and their declared arguments. */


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

/* EN/RU: See display_list.hpp. / См. display_list.hpp. */
size_t display_arity(FVM_Object *clip, const FVM_Value &name, unsigned int version)
{
    if (clip && clip->resource_kind == FVM_RESOURCE_AVM2_STAGE &&
        (core_name(name, "invalidate") || core_name(name, "isFocusInaccessible")))
    {
        return 0;
    }
    const DisplayMethod *method = find_method(name);
    if (method && clip && loader_instance(clip->owner, DisplayContainerType, fvm_movieclip_storage::object(clip)))
    {
        return method->second == VoidType ? 1 : 2;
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
        find_method(name) != 0 || display_geometry_arity(name, clip, version) != FVM_AVM2_NO_METHOD ||
        timeline_arity(name, true) != FVM_AVM2_NO_METHOD || dispatcher_method_name(name) ||
        (clip && clip->resource_kind == FVM_RESOURCE_AVM2_STAGE &&
            (core_name(name, "invalidate") || core_name(name, "isFocusInaccessible"))) ||
        (clip && text_arity(clip, name) != FVM_AVM2_NO_METHOD);
}
}
