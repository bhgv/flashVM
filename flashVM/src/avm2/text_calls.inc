/* Copyright (c) 2026 bhgv
 * [GC:] EN: Execute AS3 TextField queries and editing methods.
 * RU: Выполнять запросы и операции редактирования TextField AS3.
 */


/* [GC:] EN/RU: See text_field.hpp. / См. text_field.hpp. */
FVM_Result TextOperation::call(FVM_Object &clip, const FVM_Value &name, size_t count,
                               const FVM_Value *args, FVM_Value &out)
{
    FVM_Object *field = fvm_movieclip_text_field(&clip);
    const size_t arity = text_arity(&clip, name);
    if (!field || arity == FVM_AVM2_NO_METHOD)
    {
        return FVM_NOT_FOUND;
    }
    FVM_Context *context = clip.owner;
    const bool get_format = core_name(name, "getTextFormat");
    const bool get_runs = core_name(name, "getTextRuns");
    const bool get_xml = core_name(name, "getXMLText");
    const bool set_format = core_name(name, "setTextFormat");
    if (count > arity || count < (get_format || get_runs || get_xml ? 0 : set_format ? 1 : arity))
    {
        return raise_error(context, NativeArgumentError, "Wrong number of text arguments",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (core_name(name, "getImageReference"))
    {
        return image_reference(clip, *field, args[0], out);
    }
    fvm_detail::vector<FVM_Value> values(3);
    FVM_ValueVectorRootScope roots(context, values);
    const bool append = core_name(name, "appendText");
    const bool replace_selected = core_name(name, "replaceSelectedText");
    const bool line_at = core_name(name, "getLineIndexAtPoint");
    const bool character_at = core_name(name, "getCharIndexAtPoint");
    const size_t prefix = append ? 2 : 0;
    for (size_t i = 0; i < count; ++i)
    {
        const Type type = line_at || character_at ? NumberType : set_format && i == 0 ? TextFormatType :
            (append || replace_selected || (!get_format && !set_format && i == 2)) ? StringType : IntType;
        values[prefix + i] = args[i];
        const FVM_Result result = frame_.coerce_operand(values[prefix + i], type, FVM_AVM2_NO_CLASS);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (core_name(name, "getRawText"))
    {
        return fvm_object_get(context, field, "text", &out);
    }
    if (get_runs)
    {
        return text_runs(*field, count, values.begin(), frame_.script_.work, out);
    }
    if (get_xml)
    {
        return text_rich_xml(*field, count, values.begin(), frame_.script_.work, out);
    }
    if (core_name(name, "insertXMLText"))
    {
        const FVM_Result result = insert_text_rich_xml(*field, values.begin(), out);
        return result == FVM_OK ? fvm_stage_request_update(context) : result;
    }
    if (line_at)
    {
        return fvm_textfield_line_at(*field, values[0].number, values[1].number, out);
    }
    if (character_at)
    {
        long index = -1;
        const FVM_Result result = fvm_textfield_character_at(*field, values[0].number, values[1].number, index);
        if (result == FVM_OK)
        {
            fvm_value_number(&out, static_cast<double>(index));
        }
        return result;
    }
    if (core_name(name, "getCharBoundaries"))
    {
        FVM_TextCharacterBox box;
        const FVM_Result result = fvm_textfield_character_bounds(*field, static_cast<long>(values[0].number), box);
        if (result == FVM_NOT_FOUND)
        {
            default_value(ObjectType, out);
            return FVM_OK;
        }
        if (result != FVM_OK)
        {
            return result;
        }
        const FVM_Value bounds[] = {number(box.x), number(box.y), number(box.width), number(box.height)};
        FVM_Object *rectangle = 0;
        const FVM_Result created = fvm_construct(context, "flash.geom.Rectangle", 4, bounds, &rectangle);
        if (created == FVM_OK)
        {
            out = object(rectangle);
        }
        return created;
    }
    if (core_name(name, "getLineMetrics"))
    {
        double pixels[6];
        const FVM_Result result = fvm_textfield_line_metrics(*field, static_cast<long>(values[0].number), pixels);
        if (result != FVM_OK)
        {
            return result == FVM_NOT_FOUND ? raise_error(context, NativeRangeError, "Text line index is out of range",
                FVM_AVM2_TEXT_LINE_BOUNDS) : result;
        }
        FVM_Value fields[6];
        for (size_t i = 0; i < 6; ++i)
        {
            fvm_value_number(&fields[i], pixels[i]);
        }
        return construct_record(context, NativeTextLineMetrics, 6, fields, out);
    }
    const FVM_TextLineQuery line = text_line_method(name);
    if (line != FVM_TEXT_LINE_COUNT)
    {
        const FVM_Result queried = fvm_textfield_line_query(*field, line, static_cast<long>(values[0].number), out);
        return queried == FVM_NOT_FOUND ? raise_error(context, NativeRangeError, "Text line index is out of range",
            FVM_AVM2_TEXT_LINE_BOUNDS) : queried;
    }
    FVM_Result result = FVM_OK;
    if (replace_selected || core_name(name, "setSelection"))
    {
        FVM_Object *focused = 0;
        result = fvm_input_get_keyboard_focus(context, &focused);
        fvm_value_undefined(&out);
        if (result != FVM_OK)
        {
            return result;
        }
        if (replace_selected)
        {
            result = fvm_textfield_replace_selected(context, field, values[0], focused == &clip);
            return result == FVM_OK ? fvm_stage_request_update(context) : result;
        }
        return fvm_textfield_select(context, field, values[0].number, values[1].number, focused == &clip);
    }
    if (append)
    {
        result = fvm_object_get(context, field, "length", &values[0]);
        values[1] = values[0];
        count = 3;
    }
    if (get_format || set_format)
    {
        const size_t first = set_format ? 1 : 0;
        if (count > first && values[first].number == -1)
        {
            count = first;
        }
        else if (count == first + 2 && values[first + 1].number == -1)
        {
            result = fvm_object_get(context, field, "length", &values[first + 1]);
        }
        if (set_format)
        {
            if (values[0].type != FVM_VALUE_OBJECT)
            {
                return raise_error(context, NativeTypeError, "Missing TextFormat", NullArgument);
            }
            const FVM_Value style = values[0];
            for (size_t i = 1; i < count; ++i)
            {
                values[i - 1] = values[i];
            }
            values[count - 1] = style;
        }
    }
    if (result == FVM_OK)
    {
        const char *method = get_format ? "getTextFormat" : set_format ? "setTextFormat" : "replaceText";
        result = fvm_object_call(context, field, method, static_cast<unsigned int>(count), values.begin(), &out);
    }
    return result == FVM_OK && !get_format ? fvm_stage_request_update(context) : result;
}
