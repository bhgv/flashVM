/* Copyright (c) 2026 bhgv
 * [GC:] EN: Write authenticated native display properties using caller admission.
 * RU: Записывать свойства нативной сцены с допуском вызывающего фильма.
 */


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
