/* Copyright (c) 2026 bhgv
 * EN: Bind intrinsic properties and native method closures for AVM2.
 * RU: Связать встроенные свойства и замыкания нативных методов AVM2.
 */


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::read_core_property(const FVM_Value &receiver, const FVM_Value &key, FVM_Value &out,
                                         bool as3_namespace)
{
    const Matrix3DData *matrix3d = matrix3d_value(script_.context, receiver);
    const ProjectionData *camera = projection_value(script_.context, receiver);
    FVM_Result read = camera ? ProjectionOperation(*this).read(*receiver.object, key, out) :
        matrix3d ? Matrix3DOperation(*this).read(*matrix3d, key, out) :
        LibraryOperation(*this).contextual(receiver, key, out);
    if (read == FVM_NOT_FOUND)
    {
        read = read_core_member(script_.context, receiver, key, out, script_.movie.swf_version, script_.movie.api_profile);
    }
    if (read != FVM_NOT_FOUND)
    {
        return read;
    }
    if (core_name(key, "totalGPUMemory") && library_value_id(script_.context, receiver) == NativeContext3D)
    {
        return raise_error(script_.context, NativeReferenceError, "Context3D.totalGPUMemory requires FP21",
            FVM_AVM2_SEALED_READ_ERROR);
    }
    if ((library_value_id(script_.context, receiver) == NativeContext3D &&
         (core_name(key, "backBufferWidth") || core_name(key, "backBufferHeight") ||
          core_name(key, "maxBackBufferWidth") || core_name(key, "maxBackBufferHeight"))) ||
        (builtin_class_id(script_.context, receiver) == NativeEvent && core_name(key, "BROWSER_ZOOM_CHANGE")))
    {
        return raise_error(script_.context, NativeReferenceError, "Display scale member requires FP15",
            FVM_AVM2_SEALED_READ_ERROR);
    }
    if (library_value_id(script_.context, receiver) == NativeStageVideo &&
        stage_video_camera_denied(script_.context, key))
    {
        return raise_error(script_.context, NativeReferenceError, "StageVideo.attachCamera requires FP11.4",
            FVM_AVM2_SEALED_READ_ERROR);
    }
    const bool factory = builtin_class_id(script_.context, receiver) == NativeByteArray;
    if ((factory || byte_array(script_.context, receiver)) && binary_text_member(key, factory))
    {
        const size_t parameters = binary_text_arity(script_.context, key, factory);
        if (parameters == FVM_AVM2_NO_METHOD)
        {
            return raise_error(script_.context, NativeReferenceError, "Binary text requires AIR 51",
                FVM_AVM2_SEALED_READ_ERROR);
        }
        return bind_core_method(script_, receiver, key, parameters, out);
    }
    if (byte_array(script_.context, receiver) && byte_array_shareable_member(key) &&
        !byte_array_shareable_admitted(script_.context))
    {
        return raise_error(script_.context, NativeReferenceError, "ByteArray.shareable requires FP11.5", FVM_AVM2_SEALED_READ_ERROR);
    }
    if (byte_array(script_.context, receiver) && byte_array_atomic_member(key) &&
        byte_array_atomic_arity(script_.context, key) == FVM_AVM2_NO_METHOD)
    {
        return raise_error(script_.context, NativeReferenceError, "ByteArray atomic member requires FP11.5",
            FVM_AVM2_SEALED_READ_ERROR);
    }
    if (byte_array(script_.context, receiver) && byte_array_compression_member(key) &&
        byte_array_compression_arity(script_.context, key) == FVM_AVM2_NO_METHOD)
    {
        return raise_error(script_.context, NativeReferenceError, "ByteArray compression member requires FP10",
            FVM_AVM2_SEALED_READ_ERROR);
    }
    if (builtin_class_id(script_.context, receiver) == NativeCompressionAlgorithm && core_name(key, "LZMA"))
    {
        return raise_error(script_.context, NativeReferenceError, "LZMA requires FP11.4",
            FVM_AVM2_SEALED_READ_ERROR);
    }
    if ((builtin_class_id(script_.context, receiver) == NativePermissionStatus && permission_status_constant(key)) ||
        (builtin_class_id(script_.context, receiver) == NativePermissionEvent && core_name(key, "PERMISSION_STATUS")))
    {
        return raise_error(script_.context, NativeReferenceError, "Permission constant requires AIR",
            FVM_AVM2_SEALED_READ_ERROR);
    }
    const bool texture_format = builtin_class_id(script_.context, receiver) == NativeContext3DTextureFormat;
    const bool stage_profile = stage3d_versioned_constant_class(builtin_class_id(script_.context, receiver));
    if (texture_format && (core_name(key, "COMPRESSED_ALPHA") || core_name(key, "RGBA_HALF_FLOAT")))
    {
        return raise_error(script_.context, NativeReferenceError, "Texture format unavailable at this API level",
            FVM_AVM2_SEALED_READ_ERROR);
    }
    const bool font_type = builtin_class_id(script_.context, receiver) == NativeFontType;
    if (font_type && core_name(key, "EMBEDDED_CFF"))
    {
        return raise_error(script_.context, NativeReferenceError, "FontType.EMBEDDED_CFF requires SWF 10", FVM_AVM2_SEALED_READ_ERROR);
    }
    if (factory || builtin_class_id(script_.context, receiver) == NativePermissionStatus ||
        builtin_class_id(script_.context, receiver) == NativePermissionEvent || air_permission_event_value(receiver) ||
        builtin_class_id(script_.context, receiver) == NativeCamera || audio_output_class(library_value_id(script_.context, receiver)) ||
        audio_output_class(builtin_class_id(script_.context, receiver)) ||
        builtin_class_id(script_.context, receiver) == NativeEvent ||
        game_input_class(library_value_id(script_.context, receiver)) || game_input_class(builtin_class_id(script_.context, receiver)) ||
        standard_worker_class(library_value_id(script_.context, receiver)) || standard_worker_class(builtin_class_id(script_.context, receiver)) ||
        byte_array(script_.context, receiver) || font_type || texture_format || stage_profile || shader_class(library_value_id(script_.context, receiver)) || swf10_option_class(builtin_class_id(script_.context, receiver)) ||
        graphics_data_object(library_value_id(script_.context, receiver)) ||
        library_value_id(script_.context, receiver) == NativeFontDescription ||
        library_value_id(script_.context, receiver) == NativeElementFormat ||
        library_value_id(script_.context, receiver) == NativeFontMetrics ||
        fte_config_class(library_value_id(script_.context, receiver)) ||
        fte_config_class(builtin_class_id(script_.context, receiver)) ||
        content_element_class(library_value_id(script_.context, receiver)) ||
        content_element_class(builtin_class_id(script_.context, receiver)) ||
        library_value_id(script_.context, receiver) == NativeFileReference ||
        library_value_id(script_.context, receiver) == NativeSound)
    {
        read = read_object_property(script_, receiver, key, out);
        if (read != FVM_NOT_FOUND)
        {
            return read;
        }
    }
    const FVM_Result extension = read_extension_method(script_, receiver, key, out);
    if (extension != FVM_NOT_FOUND)
    {
        return extension;
    }
    const GlobalNative id = builtin_class_id(script_.context, receiver);
    const size_t library = library_method_arity(script_.context, receiver, key);
    if (library != FVM_AVM2_NO_METHOD)
    {
        return bind_core_method(script_, receiver, key, library, out);
    }
    if (id == NativeLoaderInfo && core_name(key, "getLoaderInfoByDefinition"))
    {
        return bind_core_method(script_, receiver, key, 1, out);
    }
    const bool array = array_receiver(script_.context, receiver);
    const Type bitmap = bitmap_value_type(script_.context, receiver);
    const FVM_AVM2ApiProfile level = native_api_level(script_.movie.swf_version, script_.movie.api_profile);
    const bool string = receiver.type == FVM_VALUE_STRING;
    const bool vector = vector_value(script_.context, receiver) != 0;
    const bool sequence = string ? air51_string_key(key) :
        (array || vector) && air51_collection_key(key);
    const size_t sequence_arity = sequence ?
        air51_sequence_arity(script_.context, key, string) : FVM_AVM2_NO_METHOD;
    if (sequence && !array && sequence_arity == FVM_AVM2_NO_METHOD)
    {
        return raise_error(script_.context, NativeReferenceError, "Sequence member requires AIR 51",
            FVM_AVM2_SEALED_READ_ERROR);
    }
    const size_t arity = sequence_arity != FVM_AVM2_NO_METHOD ? sequence_arity :
        array ? array_member_arity(key, level) :
        regex_pattern(script_.context, receiver) ? regexp_arity(key) :
        vector_value(script_.context, receiver) ? vector_arity(key, level) :
        byte_array(script_.context, receiver) ? byte_array_arity(key, script_.context) :
        fvm_date_calendar::native(script_.context, receiver) ? date_arity(key, false) :
        id == NativeDate ? date_arity(key, true) :
        graphics_owner(script_.context, receiver) ? graphics_arity(key, script_.movie.swf_version) :
        camera && core_name(key, "toMatrix3D") ? 0 :
        id == NativeMatrix3D ? matrix3d_arity(key, true) :
        matrix3d ? matrix3d_arity(key) :
        matrix_value(script_.context, receiver) ? matrix_arity(key) :
        transform_target(script_.context, receiver) ? spatial_transform_arity(key, script_.movie.swf_version) :
        (id == NativeVector3D || vector3d_value(script_.context, receiver)) ?
            vector3d_arity(key, id == NativeVector3D) :
        timer_value(script_.context, receiver) ? timer_arity(key) :
        bitmap != AnyType ? bitmap_arity(bitmap, key) :
        (id == NativePoint || id == NativeBitmapData) ?
            bitmap_arity(id == NativePoint ? PointType : BitmapDataType, key, true) :
        url_variables(script_.context, receiver) ? url_variables_arity(key) :
        record_clone(script_.context, receiver, key) ||
            (filter_value_id(script_.context, receiver) != NoNative && core_name(key, "clone")) ? 0 :
        receiver.type == FVM_VALUE_STRING ? string_member_arity(key) :
        receiver.type == FVM_VALUE_NUMBER ? number_member_arity(key) :
        receiver.type == FVM_VALUE_BOOLEAN ? boolean_member_arity(key) :
        id == NativeUtils3D ? utils3d_arity(key) :
        id == NativeMath ? math_member_arity(key) :
        id == NativeFont || loader_instance(script_.context, FontType, receiver) ? font_arity(key, id == NativeFont) :
        id == NativeString && core_name(key, "fromCharCode") ? 0 : FVM_AVM2_NO_METHOD;
    if (arity == FVM_AVM2_NO_METHOD)
    {
        if (vector_value(script_.context, receiver) &&
            collection_edit_arity(key, FVM_AVM2_API_FP19) != FVM_AVM2_NO_METHOD)
        {
            return raise_error(script_.context, NativeReferenceError, "Vector edit requires FP19",
                FVM_AVM2_SEALED_READ_ERROR);
        }
        if (graphics_owner(script_.context, receiver) &&
            graphics_arity(key, static_cast<unsigned int>(-1)) != FVM_AVM2_NO_METHOD)
        {
            return raise_error(script_.context, NativeReferenceError, "Graphics member requires a newer SWF",
                FVM_AVM2_SEALED_READ_ERROR);
        }
        return shader_dynamic(library_value_id(script_.context, receiver)) ? (fvm_value_undefined(&out), FVM_OK) : FVM_NOT_FOUND;
    }
    if (array && !as3_namespace)
    {
        int own = 0;
        const FVM_Result status = fvm_object_has_own_bytes(script_.context, receiver.object, key.string,
                                                         fvm_string_size(key), &own);
        if (status != FVM_OK)
        {
            return status;
        }
        if (own)
        {
            return get_native(script_.context, receiver, key, out);
        }
    }
    FVM_Value bound = receiver;
    if (array && !as3_namespace)
    {
        fvm_value_undefined(&bound);
    }
    return bind_core_method(script_, bound, key, arity, out);
}
