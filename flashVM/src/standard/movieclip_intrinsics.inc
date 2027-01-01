/* Copyright (c) 2027 bhgv
 * EN: Read and write intrinsic ActionScript properties.
 * RU: Читать и изменять встроенные свойства ActionScript.
 */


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
        const fvm_detail::string key(names[index]);
        const bool moved = fvm_pointer::different(*clip, key, value);
        clip->properties[key] = value;
        if (moved)
        {
            fvm_pointer::geometry(*clip);
        }
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
