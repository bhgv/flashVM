/* Copyright (c) 2026 bhgv
 * EN: Route AVM2 constructor calls to the selected built-in or authored class.
 * RU: Направить вызов конструктора AVM2 нужному встроенному или авторскому классу.
 */


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::construct(const FVM_Value &value, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_AVM2Movie *domain = fvm_avm2_class_domain(script_.context, value);
    const size_t index = domain ? class_index(*domain, value) : FVM_AVM2_NO_CLASS;
    if (index == FVM_AVM2_NO_CLASS)
    {
        const GlobalNative builtin = builtin_class_id(script_.context, value);
        if (builtin == NativeFunction)
        {
            return construct_empty_function(script_, count, out);
        }
        if (builtin == NativeXml || builtin == NativeXmlList)
        {
            return XmlOperation(*this).construct(builtin, count, args, true, out);
        }
        if (vector_class_id(builtin))
        {
            return VectorOperation(*this).construct(builtin, count, args, out);
        }
        if (builtin == NativeArray)
        {
            return construct_array(count, args, out);
        }
        if (builtin == NativeSimpleButton)
        {
            return construct_button(script_, count, args, out);
        }
        if (builtin == NativeShape || builtin == NativeSprite || builtin == NativeMovieClip)
        {
            return construct_display(script_, builtin, count, out);
        }
        if (builtin == NativeDate)
        {
            return DateOperation(*this).construct(count, args, out);
        }
        if (builtin == NativeTransform)
        {
            return construct_transform(script_.context, count, args, out);
        }
        if (builtin == NativeProjection)
        {
            return ProjectionOperation(*this).construct(count, out);
        }
        if (builtin == NativeMatrix3D)
        {
            return Matrix3DOperation(*this).construct(count, args, out);
        }
        if (builtin == NativeVector3D)
        {
            return Vector3DOperation(*this).construct(count, args, out);
        }
        if (builtin == NativeMatrix)
        {
            return MatrixOperation(*this).construct(count, args, out);
        }
        if (builtin == NativeBitmapData || builtin == NativeBitmap || builtin == NativePoint ||
            builtin == NativeRectangle || builtin == NativeColorTransform)
        {
            return BitmapOperation(*this).construct(builtin, count, args, out);
        }
        if (builtin == NativeProxy)
        {
            return count ? raise_error(script_.context, NativeArgumentError, "Proxy takes no arguments",
                FVM_AVM2_ARGUMENT_COUNT_ERROR) : new_library_value(script_.context, NativeProxy, out);
        }
        if (builtin == NativeFontDescription)
        {
            return LibraryOperation(*this).construct_description(value, count, args, out);
        }
        if (builtin == NativeFontMetrics)
        {
            return LibraryOperation(*this).construct_font_metrics(value, count, args, out);
        }
        if (builtin == NativeElementFormat)
        {
            return LibraryOperation(*this).construct_element_format(value, count, args, out);
        }
        if (builtin >= NativeTabStop && builtin <= NativeTextBlock)
        {
            return LibraryOperation(*this).construct_fte_config(value, builtin, count, args, out);
        }
        if (builtin == NativeGroupElement || (builtin >= NativeContentElement && builtin <= NativeGraphicElement))
        {
            return LibraryOperation(*this).construct_content_element(value, builtin, count, args, out);
        }
        if (builtin == NativeGraphicsPath)
        {
            return LibraryOperation(*this).construct_graphics_path(value, count, args, out);
        }
        if (graphics_data_record(builtin))
        {
            return LibraryOperation(*this).construct_graphics_data(value, builtin, count, args, out);
        }
        if (builtin == NativePermissionStatus && !fvm_air::retained(script_.movie.swf_version))
        {
            return raise_error(script_.context, NativeReferenceError, "PermissionStatus requires AIR",
                FVM_AVM2_SEALED_READ_ERROR);
        }
        if (option_constructor_class(builtin))
        {
            return construct_option(script_, value, builtin, count, out);
        }
        if (builtin == NativeTextLine)
        {
            return raise_error(script_.context, NativeArgumentError, "TextLine has no public constructor",
                FVM_AVM2_NONCONSTRUCTIBLE_CLASS_ERROR);
        }
        if (builtin == NativeUtils3D)
        {
            return raise_error(script_.context, NativeArgumentError, "Utils3D cannot be constructed",
                               FVM_AVM2_NONCONSTRUCTIBLE_CLASS_ERROR);
        }
        if (builtin == NativeClass || builtin == NativeMath)
        {
            return raise_error(script_.context, NativeTypeError, "Native type cannot be constructed",
                builtin == NativeClass ? FVM_AVM2_CLASS_CONSTRUCTOR_ERROR : FVM_AVM2_MATH_CONSTRUCTOR_ERROR);
        }
        if (library_class(builtin))
        {
            return LibraryOperation(*this).construct(builtin, count, args, out);
        }
        if (builtin == NativeURLVariables)
        {
            return QueryOperation(*this).construct(count, args, out);
        }
        if (record_class(builtin))
        {
            return construct_record(script_.context, builtin, count, args, out);
        }
        if (builtin == NativeBitmapFilter)
        {
            return raise_error(script_.context, NativeArgumentError, "BitmapFilter has no public constructor",
                FVM_AVM2_NONCONSTRUCTIBLE_CLASS_ERROR);
        }
        if (builtin > NativeBitmapFilter && builtin <= NativeDisplacementMapFilter)
        {
            return construct_filter(builtin, count, args, out);
        }
        if (builtin == NativeTextFormat)
        {
            return TextOperation(*this).construct_format(count, args, out);
        }
        if (builtin == NativeFont || builtin == NativeTextField)
        {
            return construct_text(script_, builtin, count, out);
        }
        if (event_constructor(builtin))
        {
            return EventOperation(*this).construct(builtin, count, args, out);
        }
        if (builtin == NativeTimer)
        {
            return TimerOperation(*this).construct(count, args, out);
        }
        if (builtin == NativeFrameLabel || builtin == NativeScene)
        {
            const bool scene = builtin == NativeScene;
            if (count != (scene ? 3U : 2U))
            {
                return raise_error(script_.context, NativeArgumentError, "Invalid timeline metadata constructor",
                    FVM_AVM2_ARGUMENT_COUNT_ERROR);
            }
            const Type types[] = {StringType, scene ? ArrayType : IntType, IntType};
            fvm_detail::vector<FVM_Value> values(count);
            FVM_ValueVectorRootScope roots(script_.context, values);
            for (size_t i = 0; i < count; ++i)
            {
                values[i] = args[i];
                const FVM_Result result = coerce_operand(values[i], types[i], FVM_AVM2_NO_CLASS);
                if (result != FVM_OK)
                {
                    return result;
                }
            }
            return scene ? make_scene(script_.context, values[0], values[2].number,
                                      values[1].type == FVM_VALUE_OBJECT ? values[1].object : 0, out) :
                make_frame_label(script_.context, values[0], values[1], out);
        }
        if (builtin == NativeByteArray)
        {
            return ByteArrayOperation(*this).construct(false, count, args, out);
        }
        if (builtin == NativeRegExp)
        {
            return RegexOperation(*this).construct(false, count, args, out);
        }
        if (is_scalar_class(builtin))
        {
            return scalar_class_call(builtin, count, args, out);
        }
        if (builtin == NativeObject)
        {
            return construct_object(count, args, out);
        }
        if (builtin == NativeRef)
        {
            return construct_reference(script_.context, count, args, out);
        }
        if (is_error_type(error_type(builtin)))
        {
            return construct_error(script_.context, builtin, count, args, out);
        }
        if (builtin != NoNative)
        {
            return construct_loader(script_, builtin, count, args, out);
        }
        const FVM_Result function = construct_function_instance(script_, value, count, args,
            available_, depth_ + 1, out);
        return function == FVM_NOT_FOUND ?
            construct_native(script_.context, value, static_cast<unsigned int>(count), args, out) : function;
    }
    return construct_class_value(script_, *domain, index, value, count, args, available_, depth_ + 1, out);
}
