/* Copyright (c) 2026 bhgv
 * EN: Share typed AS3 tab properties with the native focus walker.
 * RU: Хранить типизированные свойства Tab AS3 для нативного обхода фокуса.
 */
#include "tab_navigation.hpp"
#include "graphics.hpp"
#include "loader_state.hpp"
#include "names.hpp"
#include "types.hpp"
#include "../standard/movieclip_button.hpp"
#include "../standard/text_edit.hpp"
#include "flashvm/property.h"

namespace fvm_avm2
{
namespace
{


/* EN: Locate the field read by the native tab walker for this property.
 * RU: Найти хранилище свойства, которое читает нативный обход Tab. */
FVM_Object *storage(FVM_Object &clip, const char *name)
{
    if (!std::strcmp(name, "tabChildren"))
    {
        return display_matches(&clip, DisplayContainerType) ? &clip : 0;
    }
    if (!std::strcmp(name, "buttonMode"))
    {
        return display_matches(&clip, SpriteType) ? &clip : 0;
    }
    if (!std::strcmp(name, "focusRect"))
    {
        return display_matches(&clip, InteractiveObjectType) ? &clip : 0;
    }
    if (!display_matches(&clip, InteractiveObjectType))
    {
        return 0;
    }
    FVM_Object *field = fvm_movieclip_text_field(&clip);
    return field ? field : &clip;
}
}


/* EN/RU: See tab_navigation.hpp. / См. tab_navigation.hpp. */
const char *tab_property(const FVM_Value &name)
{
    const char *const names[] = {"tabEnabled", "tabIndex", "tabChildren", "focusRect", "buttonMode"};
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
    {
        if (load_name(name, names[i]))
        {
            return names[i];
        }
    }
    return 0;
}


/* EN/RU: See tab_navigation.hpp. / См. tab_navigation.hpp. */
FVM_Result read_tab_property(FVM_Object &clip, const char *name, FVM_Value &out)
{
    FVM_Object *target = storage(clip, name);
    if (!target)
    {
        return FVM_NOT_FOUND;
    }
    const FVM_Result result = fvm_object_get(clip.owner, target, name, &out);
    if (result != FVM_OK || out.type != FVM_VALUE_UNDEFINED)
    {
        return result;
    }
    if (!std::strcmp(name, "focusRect"))
    {
        default_value(ObjectType, out);
    }
    else if (!std::strcmp(name, "buttonMode"))
    {
        fvm_value_boolean(&out, false);
    }
    else if (!std::strcmp(name, "tabIndex"))
    {
        fvm_value_number(&out, -1);
    }
    else if (!std::strcmp(name, "tabChildren"))
    {
        fvm_value_boolean(&out, 1);
    }
    else
    {
        FVM_Value index;
        const FVM_Result found = fvm_object_get(clip.owner, target, "tabIndex", &index);
        if (found != FVM_OK)
        {
            return found;
        }
        FVM_Value button;
        fvm_value_undefined(&button);
        if (display_matches(&clip, SpriteType))
        {
            const FVM_Result mode = fvm_object_get(clip.owner, &clip, "buttonMode", &button);
            if (mode != FVM_OK)
            {
                return mode;
            }
        }
        fvm_value_boolean(&out, fvm_movieclip_is_button(&clip) ||
            (button.type == FVM_VALUE_BOOLEAN && button.boolean) ||
            fvm_textfield_is_input(fvm_movieclip_text_field(&clip)) ||
            (index.type == FVM_VALUE_NUMBER && index.number >= 0));
    }
    return FVM_OK;
}


/* EN/RU: See tab_navigation.hpp. / См. tab_navigation.hpp. */
FVM_Result write_tab_property(FVM_Object &clip, const char *name, const FVM_Value &value)
{
    FVM_Object *target = storage(clip, name);
    if (!target)
    {
        return FVM_NOT_FOUND;
    }
    FVM_Value converted = value;
    if (!std::strcmp(name, "focusRect"))
    {
        if (value.type != FVM_VALUE_NULL)
        {
            fvm_value_boolean(&converted, value.type == FVM_VALUE_BOOLEAN && value.boolean);
        }
        return fvm_object_set(clip.owner, target, name, &converted);
    }
    const FVM_Result result = coerce(clip.owner, converted, !std::strcmp(name, "tabIndex") ? IntType : BooleanType);
    return result == FVM_OK ? fvm_object_set(clip.owner, target, name, &converted) : result;
}
}
