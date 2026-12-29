/* Copyright (c) 2026 bhgv
 * EN: Apply Stage's typed window, presentation and focus properties.
 * RU: Применять типизированные свойства окна Stage, вывода и фокуса.
 */


/* EN/RU: See stage.hpp. / См. stage.hpp. */
FVM_Result write_stage(FVM_Object &stage, FVM_Object *caller, const FVM_Value &name, const FVM_Value &value,
                       FVM_ExecutionWorkScope &work, size_t available, unsigned int depth, unsigned int version)
{
    FVM_Context *context = stage.owner;
    if (current_stage(stage))
    {
        if (stage_scale_property(&stage, name, version))
        {
            return raise_error(context, NativeReferenceError, "Stage scale is read-only", FVM_AVM2_READ_ONLY_ERROR);
        }
        const FVM_Result fullscreen = write_fullscreen(stage, caller, name, value);
        if (fullscreen != FVM_NOT_FOUND)
        {
            return fullscreen;
        }
    }
    if (current_stage(stage) && load_name(name, "stageVideos") && stage_video_visible(stage, caller))
    {
        return raise_error(context, NativeReferenceError, "Stage.stageVideos is read-only", FVM_AVM2_READ_ONLY_ERROR);
    }
    if (current_stage(stage) && (load_name(name, "stageWidth") || load_name(name, "stageHeight")))
    {
        if (!fvm_connections::same_origin(fvm_connections::origin(context, caller),
                                           fvm_connections::origin(context, stage_document(stage))))
        {
            return raise_error(context, NativeSecurityError, "Stage dimensions belong to a different sandbox", 2121);
        }
        /* EN: Player window dimensions are controlled by the host. Still coerce the typed assignment.
         * RU: Размеры окна Flash Player задаёт хост. Выполнить преобразование типизированного присваивания. */
        FVM_Value pixels = value;
        return coerce(context, pixels, IntType);
    }
    if (current_stage(stage) && load_name(name, "stageFocusRect"))
    {
        FVM_Value enabled = value;
        const FVM_Result result = coerce(context, enabled, BooleanType);
        if (result == FVM_OK)
        {
            context->avm1_stage_focus_rect = enabled.boolean != 0;
        }
        return result;
    }
    if (current_stage(stage) && load_name(name, "frameRate"))
    {
        FVM_Value rate = value;
        const FVM_Result result = coerce(context, rate, NumberType);
        if (result == FVM_OK && rate.number == rate.number)
        {
            context->swf_rate_override = rate.number < FVM_SWF_STAGE_MIN_RATE ? FVM_SWF_STAGE_MIN_RATE :
                rate.number > FVM_SWF_STAGE_MAX_RATE ? FVM_SWF_STAGE_MAX_RATE : rate.number;
        }
        return result;
    }
    if (spatial_display_property(name, version))
    {
        return raise_error(context, NativeIllegalOperationError, "Stage does not implement this setter",
            FVM_AVM2_DISPLAY_STAGE_UNIMPLEMENTED);
    }
    for (size_t i = 0; i < sizeof(RestrictedSetters) / sizeof(*RestrictedSetters); ++i)
    {
        if (load_name(name, RestrictedSetters[i]))
        {
            return raise_error(context, NativeIllegalOperationError, "Stage does not implement this setter",
                FVM_AVM2_DISPLAY_STAGE_UNIMPLEMENTED);
        }
    }
    if (current_stage(stage) && load_name(name, "quality"))
    {
        FVM_Value quality = value;
        const FVM_Result converted = coerce(context, quality, StringType);
        if (converted != FVM_OK || quality.type == FVM_VALUE_NULL)
        {
            return converted;
        }
        const FVM_StageQuality previous = context->stage_quality;
        const FVM_Result result = fvm_movieclip_quality_write(context, false, quality);
        if (result == FVM_OK && context->stage_quality != previous)
        {
            context->stage_update_pending = true;
        }
        return result;
    }
    if (current_stage(stage) && (load_name(name, "doubleClickEnabled") || load_name(name, "mouseChildren")))
    {
        return write_input_property(stage, input_property(name, &stage), value);
    }
    if (current_stage(stage) && load_name(name, "tabChildren"))
    {
        return write_tab_property(stage, "tabChildren", value);
    }
    if (current_stage(stage) && load_name(name, "focus"))
    {
        FVM_Value focus = value;
        FVM_Result result = coerce(context, focus, InteractiveObjectType);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Object *previous = 0;
        result = fvm_stage_focus_get(context, &previous);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Object *next = focus.type == FVM_VALUE_OBJECT ? focus.object : 0;
        FVM_ObjectRootScope old_root(context, previous), new_root(context, next);
        result = fvm_stage_focus_set(context, next);
        if (result == FVM_OK && previous != next)
        {
            result = fvm_textfield_focus_preview(context, fvm_movieclip_text_field(previous),
                                                 fvm_movieclip_text_field(next));
        }
        return result == FVM_OK ? focus_stage_event(context, previous, next, work, available, depth) : result;
    }
    if (current_stage(stage) && (load_name(name, "scaleMode") || load_name(name, "align") ||
                                 load_name(name, "showDefaultContextMenu")))
    {
        FVM_Value native;
        const FVM_Result result = fvm_get_global(context, "Stage", &native);
        if (result != FVM_OK || native.type != FVM_VALUE_OBJECT)
        {
            return result == FVM_OK ? FVM_NOT_FOUND : result;
        }
        return fvm_object_set(context, native.object, policy_property(name), &value);
    }
    return raise_error(context, NativeReferenceError, "Stage property is read-only", FVM_AVM2_READ_ONLY_ERROR);
}
