/* Copyright (c) 2026 bhgv
 * EN: Expose selected AS3 display scalars on the existing root clip.
 * RU: Предоставить поддерживаемые свойства AS3 у существующего корневого клипа.
 */
#include "fte_line_display.hpp"
#include "native_library.hpp"
#include "shader_filter.hpp"
#include "host_bindings.hpp"
#include "simple_button.hpp"
#include "../standard/movieclip_button.hpp"
#include "../standard/movieclip_effects.hpp"
#include "../standard/clip_filters.hpp"
#include "../swf/button_constants.h"
#include "abc_ids.h"
#include "bitmap.hpp"
#include "bound_method.hpp"
#include "display_list.hpp"
#include "events.hpp"
#include "graphics.hpp"
#include "movie_security.hpp"
#include "input_target.hpp"
#include "tab_navigation.hpp"
#include "loader.hpp"
#include "loader_stream.hpp"
#include "loader_state.hpp"
#include "timeline_scenes.hpp"
#include "stage.hpp"
#include "text_field.hpp"
#include "display_transform.hpp"
#include "display_spatial.hpp"
#include "library_scene_values.hpp"
#include "library_mixer.hpp"
#include "../standard/movieclip_viewport.hpp"
#include "../standard/geometry_support.hpp"
#include "flashvm/stage.h"
#include "flashvm/mouse.h"
#include "flashvm/scene3d.h"
#include "../swf/format_constants.h"
#include <limits>
#include <cmath>
#include "flashvm/property.h"
#include "../avm1/display_property_ids.h"
#include "../core/native_call_guard.hpp"
#include "../standard/movieclip_mask.hpp"
#include "../standard/movieclip_scale_grid.hpp"
#include "../standard/movieclip_state.hpp"
#include "../standard/movieclip_storage.hpp"
#include "../standard/movieclip_scene.hpp"
#include <cstring>

namespace fvm_avm2
{
namespace
{


#include "display_viewport.inc"


/* [GC:] EN: Restrict local audio routing to Sprite descendants and SimpleButton.
 * RU: Разрешать локальную маршрутизацию только потомкам Sprite и SimpleButton. */
bool sound_property(FVM_Object *clip, const FVM_Value &name)
{
    return load_name(name, "soundTransform") &&
        (!clip || display_matches(clip, SpriteType) || fvm_movieclip_is_as3_button(clip));
}


/* EN: Match counted public display names. Only MovieClip exposes timeline fields.
 * RU: Сопоставить публичные свойства с длинами. Поля шкалы доступны у MovieClip. */
unsigned int display_property(const FVM_Value &name, bool movieclip)
{
    struct Member
    {
        const char *name;  /* Public AS3 property name. */
        unsigned int id;   /* Existing native clip storage property. */
        bool timeline;     /* Requires a MovieClip display base. */
    };
    const Member members[] = {
        {"x", FVM_AVM1_PROPERTY_X, false},
        {"y", FVM_AVM1_PROPERTY_Y, false},
        {"rotation", FVM_AVM1_PROPERTY_ROTATION, false},
        {"scaleX", FVM_AVM1_PROPERTY_XSCALE, false},
        {"scaleY", FVM_AVM1_PROPERTY_YSCALE, false},
        {"alpha", FVM_AVM1_PROPERTY_ALPHA, false},
        {"visible", FVM_AVM1_PROPERTY_VISIBLE, false},
        {"width", FVM_AVM1_PROPERTY_WIDTH, false},
        {"height", FVM_AVM1_PROPERTY_HEIGHT, false},
        {"mouseX", FVM_AVM1_PROPERTY_XMOUSE, false},
        {"mouseY", FVM_AVM1_PROPERTY_YMOUSE, false},
        {"name", FVM_AVM1_PROPERTY_NAME, false},
        {"totalFrames", FVM_AVM1_PROPERTY_TOTAL_FRAMES, true}
    };
    if (name.type == FVM_VALUE_STRING)
    {
        const size_t length = fvm_value_string_size(&name);
        for (size_t i = 0; i < sizeof(members) / sizeof(members[0]); ++i)
        {
            if ((!members[i].timeline || movieclip) && length == std::strlen(members[i].name) &&
                std::memcmp(name.string, members[i].name, length) == 0)
            {
                return members[i].id;
            }
        }
    }
    return FVM_AVM1_PROPERTY_COUNT;
}


/* EN: Match native accessibility metadata for a display base and return its managed slot type.
 * RU: Сопоставить метаданные доступности объекта сцены с типом управляемого поля. */
Type accessibility_field(FVM_Object *clip, const FVM_Value &name, const char *&key)
{
    if (load_name(name, "accessibilityProperties"))
    {
        key = "$avm2AccessibilityProperties";
        return AccessibilityPropertiesType;
    }
    if (load_name(name, "accessibilityImplementation") && (!clip || display_matches(clip, InteractiveObjectType)))
    {
        key = "$avm2AccessibilityImplementation";
        return AccessibilityImplementationType;
    }
    return AnyType;
}
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
bool has_display_property(FVM_Object *clip, const FVM_Value &name, bool movieclip, unsigned int version)
{
    const char *accessibility = 0;
    return fte_line_property(clip, name) || spatial_display_property(name, version) || load_name(name, "parent") || load_name(name, "root") || load_name(name, "stage") ||
        load_name(name, "numChildren") || load_name(name, "loaderInfo") || load_name(name, "mask") ||
        (load_name(name, "textSnapshot") && (!clip || display_matches(clip, DisplayContainerType))) ||
        load_name(name, "filters") || load_name(name, "cacheAsBitmap") || load_name(name, "blendMode") ||
        bitmap_display_property(name) || has_text_property(clip, name) ||
        load_name(name, "transform") || load_name(name, "scale9Grid") || viewport_property(name) ||
        (load_name(name, "contextMenu") && (!clip || display_matches(clip, InteractiveObjectType))) ||
        ((load_name(name, "hitArea") || load_name(name, "dropTarget")) && (!clip || display_matches(clip, SpriteType))) ||
        sound_property(clip, name) || (load_name(name, "graphics") && (!clip || display_role(clip) != NativeTextLine)) || input_property(name, clip) || tab_property(name) ||
        button_state_property(clip, name) ||
        accessibility_field(clip, name, accessibility) != AnyType ||
        (load_name(name, "trackAsMenu") && (!clip || movieclip || fvm_movieclip_is_as3_button(clip))) ||
        (movieclip && (has_timeline_property(name) || movieclip_playing_property(clip, name, version))) ||
        (load_name(name, "enabled") && (movieclip || fvm_movieclip_is_as3_button(clip))) ||
        display_property(name, movieclip) != FVM_AVM1_PROPERTY_COUNT;
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
FVM_Result get_display_property(FVM_Context *context, FVM_Object *clip, const FVM_Value &name, bool movieclip,
                                 FVM_ExecutionWorkScope &work, FVM_Value &out, unsigned int version)
{
    if (fte_line_property(clip, name))
    {
        return read_fte_line(clip, name, out);
    }
    const FVM_Result spatial = read_display_spatial(*clip, name, version, out);
    if (spatial != FVM_NOT_FOUND)
    {
        return spatial;
    }
    const char *accessibility = 0;
    if (accessibility_field(clip, name, accessibility) != AnyType)
    {
        FVM_Object *value = 0;
        fvm_movieclip_storage::private_object(clip, accessibility, value);
        out = fvm_movieclip_storage::object(value);
        return FVM_OK;
    }
    if (sound_property(clip, name))
    {
        return read_sound_transform(*context, clip, out);
    }
    if (load_name(name, "dropTarget") && display_matches(clip, SpriteType))
    {
        return read_drop_target(*clip, work, out);
    }
    if (load_name(name, "textSnapshot"))
    {
        return text_snapshot(*clip, work, out);
    }
    if (load_name(name, "contextMenu"))
    {
        return read_library_member(context, fvm_movieclip_storage::object(clip), name, out);
    }
    const unsigned int button_slot = button_state_property(clip, name);
    if (button_slot)
    {
        return read_button_state(*clip, button_slot, out);
    }
    if (load_name(name, "trackAsMenu") && (movieclip || fvm_movieclip_is_as3_button(clip)))
    {
        fvm_value_boolean(&out, tracks_menu(clip));
        return FVM_OK;
    }
    if (load_name(name, "transform"))
    {
        return read_display_transform(*clip, out);
    }
    if (const fvm_detail::string *key = viewport_property(name))
    {
        return read_viewport(*clip, *key, out);
    }
    if (load_name(name, "scale9Grid"))
    {
        FVM_NativeCallGuard guard(context);
        return fvm_movieclip_scale_grid::scale_grid_get(context, clip, 0, 0, &out, 0);
    }
    if (load_name(name, "hitArea") && display_matches(clip, SpriteType))
    {
        return read_hit_area(*clip, out);
    }
    if (movieclip && (has_timeline_property(name) || movieclip_playing_property(clip, name, version)))
    {
        return read_timeline_property(*clip, name, work, out);
    }
    if (load_name(name, "enabled") && (movieclip || fvm_movieclip_is_as3_button(clip)))
    {
        const FVM_Result result = fvm_object_get(context, clip, "enabled", &out);
        if (result != FVM_OK)
        {
            return result;
        }
        if (out.type == FVM_VALUE_UNDEFINED)
        {
            fvm_value_boolean(&out, true);
            return FVM_OK;
        }
        return coerce(context, out, BooleanType);
    }
    if (load_name(name, "filters") || load_name(name, "cacheAsBitmap"))
    {
        return fvm_clip_effect_read(context, clip, load_name(name, "filters"), out);
    }
    if (load_name(name, "blendMode"))
    {
        return fvm_movieclip_read_blend(*clip, out);
    }
    if (load_name(name, "graphics"))
    {
        return display_graphics(clip, out);
    }
    if (bitmap_display_property(name))
    {
        return read_bitmap_display(*clip, name, out);
    }
    if (has_text_property(clip, name))
    {
        return read_text_property(*clip, name, out);
    }
    if (load_name(name, "mask"))
    {
        FVM_NativeCallGuard guard(context);
        FVM_Object *mask = 0;
        const FVM_Result result = fvm_movieclip_mask_link(context, clip, false, mask);
        out = fvm_movieclip_storage::object(mask);
        return result;
    }
    const char *tab = tab_property(name);
    if (tab)
    {
        return read_tab_property(*clip, tab, out);
    }
    const char *input = input_property(name, clip);
    if (input)
    {
        fvm_value_boolean(&out, input_enabled(clip, input));
        return FVM_OK;
    }
    if (load_name(name, "parent"))
    {
        FVM_Object *parent = 0;
        FVM_Result result = display_parent(*clip, parent, true);
        if (result == FVM_OK)
        {
            result = check_display_script(context, parent);
        }
        if (result == FVM_OK)
        {
            out = fvm_movieclip_storage::object(parent);
        }
        return result;
    }
    if (load_name(name, "stage") || load_name(name, "root"))
    {
        return display_stage_link(*clip, load_name(name, "stage"), out);
    }
    if (load_name(name, "numChildren"))
    {
        if (!display_matches(clip, DisplayContainerType))
        {
            return FVM_NOT_FOUND;
        }
        FVM_Object *children = 0;
        const FVM_Result result = fvm_movieclip_scene_children(clip, &children);
        if (result == FVM_OK)
        {
            fvm_value_number(&out, static_cast<double>(children->indexed.size()));
        }
        return result;
    }
    /* EN: rotationZ is an alias of the legacy rotation for a flat SWF10 clip.
     * RU: rotationZ является псевдонимом прежнего rotation для 2D-клипа SWF10. */
    const unsigned int id = spatial_display_property(name, version) && load_name(name, "rotationZ") ?
        FVM_AVM1_PROPERTY_ROTATION : display_property(name, movieclip);
    if (id == FVM_AVM1_PROPERTY_COUNT)
    {
        return FVM_UNSUPPORTED;
    }
    if (version >= FVM_SWF_VERSION_10 && (id == FVM_AVM1_PROPERTY_XMOUSE || id == FVM_AVM1_PROPERTY_YMOUSE))
    {
        /* EN: Share the live camera/ray with MouseEvent; a flat ancestry
         * keeps the original versioned AVM1 property adapter below.
         * RU: Использовать камеру/луч как у MouseEvent; для плоской цепочки
         * оставить прежний версионный адаптер свойства AVM1 ниже. */
        FVM_Scene3DMatrix world;
        FVM_Scene3DCamera camera;
        FVM_Result result = fvm_scene3d_clip_projection_state(context, clip, 1, &world, &camera);
        if (result == FVM_OK)
        {
            double x, y, lx, ly;
            result = fvm_input_get_pointer(context, &x, &y);
            if (result != FVM_OK)
            {
                return result;
            }
            result = fvm_scene3d_unproject(&world, &camera, x, y, &lx, &ly);
            if (result == FVM_INVALID_ARGUMENT)
            {
                lx = ly = std::numeric_limits<double>::quiet_NaN();
                result = FVM_OK;
            }
            if (result == FVM_OK)
            {
                fvm_value_number(&out, id == FVM_AVM1_PROPERTY_XMOUSE ? lx : ly);
            }
            return result;
        }
        if (result != FVM_NOT_FOUND)
        {
            return result;
        }
    }
    const FVM_Result result = fvm_movieclip_get_action_property(context, clip, id, &out);
    if (result == FVM_OK && (id == FVM_AVM1_PROPERTY_XSCALE || id == FVM_AVM1_PROPERTY_YSCALE ||
                            id == FVM_AVM1_PROPERTY_ALPHA))
    {
        out.number /= FVM_AVM2_DISPLAY_PERCENT;
    }
    return result;
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
FVM_Result set_display_property(FVM_Context *context, FVM_Object *clip, const FVM_Value &name, bool movieclip,
                                 const FVM_Value &value, unsigned int version)
{
    if (display_role(clip) == NativeTextLine)
    {
        const FVM_Result line = write_fte_line(clip, name, value);
        if (line != FVM_NOT_FOUND)
        {
            return line;
        }
    }
    const FVM_Result spatial = write_display_spatial(*clip, name, version, value);
    if (spatial != FVM_NOT_FOUND)
    {
        return spatial;
    }
    const char *accessibility = 0;
    const Type accessibility_type = accessibility_field(clip, name, accessibility);
    if (accessibility_type != AnyType)
    {
        FVM_Value field = value;
        const FVM_Result result = coerce(context, field, accessibility_type);
        if (result == FVM_OK)
        {
            clip->properties[accessibility] = field;
        }
        return result;
    }
    if (load_name(name, "contextMenu"))
    {
        return write_library_member(context, fvm_movieclip_storage::object(clip), name, value);
    }
    const unsigned int button_slot = button_state_property(clip, name);
    if (button_slot)
    {
        return write_button_state(*clip, button_slot, value);
    }
    if (sound_property(clip, name))
    {
        return write_sound_transform(*context, clip, value);
    }
    if (load_name(name, "trackAsMenu") && (movieclip || fvm_movieclip_is_as3_button(clip)))
    {
        return write_menu_tracking(*clip, value);
    }
    if (load_name(name, "transform"))
    {
        return write_display_transform(*clip, value, version);
    }
    if (const fvm_detail::string *key = viewport_property(name))
    {
        return write_viewport(*clip, *key, value);
    }
    if (load_name(name, "scale9Grid"))
    {
        FVM_Value rectangle = value;
        const FVM_Result coerced = coerce(context, rectangle, RectangleType);
        if (coerced == FVM_ERROR)
        {
            return raise_error(context, NativeTypeError, "scale9Grid requires a Rectangle", FVM_AVM2_COERCION_ERROR);
        }
        if (coerced != FVM_OK)
        {
            return coerced;
        }
        FVM_Value ignored;
        FVM_NativeCallGuard guard(context);
        const FVM_Result status = fvm_movieclip_scale_grid::scale_grid_set(context, clip, 1, &rectangle, &ignored, 0);
        return status == FVM_INVALID_ARGUMENT ?
            raise_error(context, NativeArgumentError, "Invalid scale9Grid rectangle", FVM_AVM2_SCALE_GRID_ARGUMENT_ERROR) : status;
    }
    if (load_name(name, "hitArea") && display_matches(clip, SpriteType))
    {
        return write_hit_area(*clip, value);
    }
    if (load_name(name, "enabled") && (movieclip || fvm_movieclip_is_as3_button(clip)))
    {
        FVM_Value enabled = value;
        FVM_Result result = coerce(context, enabled, BooleanType);
        if (result == FVM_OK && !enabled.boolean && fvm_movieclip_is_as3_button(clip))
        {
            result = fvm_movieclip_button_frame(context, clip, FVM_BUTTON_UP_FRAME);
        }
        return result == FVM_OK ? fvm_object_set(context, clip, "enabled", &enabled) : result;
    }
    if (load_name(name, "blendMode"))
    {
        FVM_Value converted = value;
        const FVM_Result status = coerce(context, converted, StringType);
        if (status != FVM_OK)
        {
            return status;
        }
        const unsigned int mode = fvm_movieclip_blend_selector(converted);
        return mode ? fvm_movieclip_write_blend(*clip, mode) :
            raise_error(context, NativeArgumentError, "Invalid blendMode", FVM_AVM2_BLEND_MODE_ERROR);
    }
    const bool filters = load_name(name, "filters");
    if (filters || load_name(name, "cacheAsBitmap"))
    {
        FVM_Value converted = value;
        const FVM_Result result = coerce(context, converted, filters ? ArrayType : BooleanType);
        return result != FVM_OK ? result : fvm_clip_effect_write(context, clip, filters, converted);
    }
    if (has_text_property(clip, name))
    {
        return write_text_property(*clip, name, value);
    }
    if (load_name(name, "mask"))
    {
        FVM_Value mask = value;
        const FVM_Result result = coerce(context, mask, DisplayObjectType);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Value ignored;
        FVM_NativeCallGuard guard(context);
        return fvm_movieclip_set_mask(context, clip, 1, &mask, &ignored, 0);
    }
    const char *tab = tab_property(name);
    if (tab)
    {
        return write_tab_property(*clip, tab, value);
    }
    const char *input = input_property(name, clip);
    if (input)
    {
        return write_input_property(*clip, input, value);
    }
    /* EN: rotationZ is an alias of the legacy rotation for a flat SWF10 clip.
     * RU: rotationZ является псевдонимом прежнего rotation для 2D-клипа SWF10. */
    const unsigned int id = spatial_display_property(name, version) && load_name(name, "rotationZ") ?
        FVM_AVM1_PROPERTY_ROTATION : display_property(name, movieclip);
    if (id == FVM_AVM1_PROPERTY_COUNT || id == FVM_AVM1_PROPERTY_CURRENT_FRAME ||
        id == FVM_AVM1_PROPERTY_TOTAL_FRAMES || id == FVM_AVM1_PROPERTY_XMOUSE || id == FVM_AVM1_PROPERTY_YMOUSE)
    {
        return raise_error(context, NativeReferenceError, "Display property is read-only", FVM_AVM2_READ_ONLY_ERROR);
    }
    FVM_Value converted = value;
    const Type type = id == FVM_AVM1_PROPERTY_NAME ? StringType :
        id == FVM_AVM1_PROPERTY_VISIBLE ? BooleanType : NumberType;
    const FVM_Result result = coerce(context, converted, type);
    if (result != FVM_OK)
    {
        return result;
    }
    if ((id == FVM_AVM1_PROPERTY_WIDTH || id == FVM_AVM1_PROPERTY_HEIGHT) &&
        display_role(clip) == NativeVideo && !(converted.number >= 0))
    {
        return FVM_OK;
    }
    if (id == FVM_AVM1_PROPERTY_VISIBLE)
    {
        fvm_value_number(&converted, converted.boolean ? 1 : 0);
    }
    else if (id == FVM_AVM1_PROPERTY_XSCALE || id == FVM_AVM1_PROPERTY_YSCALE || id == FVM_AVM1_PROPERTY_ALPHA)
    {
        converted.number *= FVM_AVM2_DISPLAY_PERCENT;
    }
    return fvm_movieclip_set_action_property(context, clip, id, converted);
}


#include "display_member_read.inc"

}
