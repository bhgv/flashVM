/* Copyright (c) 2026 bhgv
 * EN: Dispatch native AVM2 receiver calls with the current activation.
 * RU: Выполнять вызовы нативных методов AVM2 в текущей активации.
 */


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::call_core_member(const FVM_Value &receiver, const FVM_Value &key,
                                       size_t count, const FVM_Value *args, FVM_Value &out, bool as3)
{
    if (key.type != FVM_VALUE_STRING)
    {
        return FVM_NOT_FOUND;
    }
    bool synthetic;
    if (receiver.type == FVM_VALUE_OBJECT &&
        extension_method_arity(script_.context, receiver.object, key, synthetic) != FVM_AVM2_NO_METHOD)
    {
        return call_native(script_.context, receiver, key, static_cast<unsigned int>(count), args, out);
    }
    if (builtin_class_id(script_.context, receiver) == NativeByteArray && binary_text_member(key, true))
    {
        return ByteArrayOperation(*this).binary_text(0, key, count, args, out);
    }
    const GlobalNative receiver_type = library_value_id(script_.context, receiver);
    if (receiver_type == NativeStageVideo && stage_video_camera_denied(script_.context, key))
    {
        return raise_error(script_.context, NativeReferenceError, "StageVideo.attachCamera requires FP11.4",
            FVM_AVM2_SEALED_READ_ERROR);
    }
    if (receiver_type == NativeFileReference && file_load_member(key) && !file_load_supported(script_.context))
    {
        return raise_error(script_.context, NativeReferenceError, "FileReference member requires SWF 10", FVM_AVM2_SEALED_READ_ERROR);
    }
    if (receiver_type == NativeSound && sound_extract_member(key) && !sound_extract_supported(script_.context))
    {
        return raise_error(script_.context, NativeReferenceError, "Sound.extract requires SWF 10", FVM_AVM2_SEALED_READ_ERROR);
    }
    if ((receiver_type == NativeExtensionInfo || game_input_class(receiver_type) || game_input_class(builtin_class_id(script_.context, receiver)) ||
         standard_worker_class(receiver_type) || standard_worker_class(builtin_class_id(script_.context, receiver)) || shader_class(receiver_type) || graphics_data_object(receiver_type) || receiver_type == NativeFileReference || receiver_type == NativeSound || receiver_type == NativeStageVideo || stage3d_class(receiver_type) ||
         receiver_type == NativeSocket || builtin_class_id(script_.context, receiver) == NativeEvent ||
         receiver_type == NativeMicrophone || receiver_type == NativeMicrophoneEnhancedOptions ||
         builtin_class_id(script_.context, receiver) == NativeMicrophone ||
         builtin_class_id(script_.context, receiver) == NativeMicrophoneEnhancedMode) &&
        object_property_arity(key) != FVM_AVM2_NO_METHOD)
    {
        return ObjectPropertyOperation(*this).call(receiver, key, count, args, out);
    }
    if (library_method_arity(script_.context, receiver, key) != FVM_AVM2_NO_METHOD)
    {
        return LibraryOperation(*this).call(receiver, key, count, args, out);
    }
    if (url_variables(script_.context, receiver) && url_variables_arity(key) != FVM_AVM2_NO_METHOD)
    {
        return QueryOperation(*this).call(*receiver.object, url_variables_arity(key), count, args, out);
    }
    if (record_clone(script_.context, receiver, key))
    {
        return clone_record(*receiver.object, count, out);
    }
    if (filter_value_id(script_.context, receiver) != NoNative && core_name(key, "clone"))
    {
        return clone_filter(*receiver.object, count, out);
    }
    if (receiver.type == FVM_VALUE_STRING)
    {
        return air51_string_key(key) ? air51_string(receiver, key, count, args, out) :
            call_string(receiver, key, count, args, out);
    }
    if (receiver.type == FVM_VALUE_NUMBER)
    {
        return call_number_member(receiver, key, count, args, out);
    }
    if (receiver.type == FVM_VALUE_BOOLEAN)
    {
        if (boolean_member_arity(key) == FVM_AVM2_NO_METHOD)
        {
            return FVM_NOT_FOUND;
        }
        if (count)
        {
            return raise_error(script_.context, NativeArgumentError, "Boolean method takes no arguments",
                               FVM_AVM2_ARGUMENT_COUNT_ERROR);
        }
        if (core_name(key, "toString"))
        {
            fvm_value_string(&out, receiver.boolean ? "true" : "false");
        }
        else
        {
            out = receiver;
        }
        return FVM_OK;
    }
    if (regex_pattern(script_.context, receiver))
    {
        return RegexOperation(*this).method(receiver, key, count, args, out);
    }
    if (VectorValue *vector = vector_value(script_.context, receiver))
    {
        if (air51_collection_key(key))
        {
            return air51_collection(receiver, key, count, args, out);
        }
        VectorOperation op(*this);
        const size_t edit = collection_edit_arity(key,
            native_api_level(script_.movie.swf_version, script_.movie.api_profile));
        if (edit != FVM_AVM2_NO_METHOD)
        {
            return op.edit(*vector, edit == 2, count, args, out);
        }
        if (collection_edit_arity(key, FVM_AVM2_API_FP19) != FVM_AVM2_NO_METHOD)
        {
            return raise_error(script_.context, NativeReferenceError, "Vector edit requires FP19",
                FVM_AVM2_SEALED_READ_ERROR);
        }
        if (core_name(key, "splice"))
        {
            return op.splice(*vector, count, args, out);
        }
        if (core_name(key, "sort"))
        {
            if (count != 1)
            {
                return raise_error(script_.context, NativeArgumentError, "Vector.sort expects one argument",
                                   FVM_AVM2_ARGUMENT_COUNT_ERROR);
            }
            const FVM_Result status = sort_array(receiver, false, count, args, out);
            if (as3 && status == FVM_OK)
            {
                out = receiver;
            }
            return status;
        }
        if (vector_callback_arity(key) != FVM_AVM2_NO_METHOD)
        {
            const FVM_Result status = op.callbacks(receiver, *vector, key, count, args, out);
            /* EN: Before SWF 13 only the explicit AS3 wrapper discarded the mapped Vector.
             * RU: До SWF 13 результат map отбрасывала только явная обёртка пространства AS3. */
            if (as3 && status == FVM_OK && script_.movie.swf_version < FVM_SWF_VERSION_13 && core_name(key, "map"))
            {
                fvm_value_undefined(&out);
            }
            return status;
        }
        return vector_sequence_arity(key) != FVM_AVM2_NO_METHOD ?
            op.sequence(receiver, *vector, key, count, args, out) : op.method(*vector, key, count, args, out);
    }
    ByteArray *bytes = byte_array(script_.context, receiver);
    if (bytes)
    {
        if (object_property_arity(key) != FVM_AVM2_NO_METHOD)
        {
            return ObjectPropertyOperation(*this).call(receiver, key, count, args, out);
        }
        return ByteArrayOperation(*this).method(*bytes, key, count, args, out);
    }
    FVM_Object *date = fvm_date_calendar::native(script_.context, receiver);
    if (date)
    {
        return DateOperation(*this).method(*date, key, count, args, out);
    }
    FVM_Object *clip = graphics_owner(script_.context, receiver);
    if (clip)
    {
        return GraphicsOperation(*this).method(*clip, key, count, args, out);
    }
    if (FVM_Object *matrix = matrix_value(script_.context, receiver))
    {
        return MatrixOperation(*this).method(*matrix, key, count, args, out);
    }
    if (FVM_Object *target = transform_target(script_.context, receiver))
    {
        return call_spatial_transform(*target, key, count, args, out, script_.movie.swf_version);
    }
    if (projection_value(script_.context, receiver))
    {
        return ProjectionOperation(*this).method(*receiver.object, key, count, out);
    }
    if (matrix3d_value(script_.context, receiver))
    {
        return Matrix3DOperation(*this).method(*receiver.object, key, count, args, out);
    }
    if (FVM_Object *v = vector3d_value(script_.context, receiver))
    {
        return Vector3DOperation(*this).method(v, key, count, args, out);
    }
    if (array_receiver(script_.context, receiver))
    {
        return visit_array(receiver, key, count, args, out);
    }
    if (FVM_Object *timer = timer_value(script_.context, receiver))
    {
        if (timer_arity(key) != FVM_AVM2_NO_METHOD)
        {
            return TimerOperation(*this).method(*timer, key, count, out);
        }
    }
    const Type bitmap = bitmap_value_type(script_.context, receiver);
    if (bitmap != AnyType)
    {
        return BitmapOperation(*this).method(*receiver.object, bitmap, key, count, args, out);
    }
    if (script_.owns(receiver))
    {
        const GlobalNative member = bound_global_function(key);
        if (member != NoNative)
        {
            return call_global_function(member, count, args, out);
        }
    }
    const GlobalNative id = builtin_class_id(script_.context, receiver);
    if ((id == NativePermissionStatus || id == NativePermissionEvent || air_permission_event_value(receiver) || id == NativeCamera || id == NativeFontType || stage3d_versioned_constant_class(id) || ((swf10_option_class(id) || id == NativeContext3DTextureFormat) &&
        native_version_allowed(id, script_.movie.swf_version, script_.movie.api_profile))) &&
        object_property_arity(key) != FVM_AVM2_NO_METHOD)
    {
        return ObjectPropertyOperation(*this).call(receiver, key, count, args, out);
    }
    if (id == NativeVector3D)
    {
        return Vector3DOperation(*this).method(0, key, count, args, out);
    }
    if (id == NativeLoaderInfo && core_name(key, "getLoaderInfoByDefinition"))
    {
        return call_loader(script_, receiver, key, count, args, out, available_, depth_ + 1);
    }
    if (id == NativeRef && core_name(key, "lexical"))
    {
        if (count != 1)
        {
            return raise_error(script_.context, NativeArgumentError, "Ref.lexical expects one name",
                FVM_AVM2_ARGUMENT_COUNT_ERROR);
        }
        if (args[0].type != FVM_VALUE_STRING)
        {
            return raise_error(script_.context, NativeTypeError, "Ref.lexical requires a string name",
                FVM_AVM2_COERCION_ERROR);
        }
        for (size_t depth = outer_count_ + scopes_.size(); depth > 0; --depth)
        {
            const size_t index = depth - 1;
            const FVM_Value &scope = scope_at(index);
            if (!with_scope_at(index) && activation_scope(script_.movie, scope))
            {
                const FVM_Result result = capture_activation_ref(script_.context, *scope.object, args[0], out, true);
                if (result == FVM_INVALID_ARGUMENT)
                {
                    return raise_error(script_.context, NativeReferenceError, "Lexical name has no unique writable slot",
                        FVM_AVM2_READ_ONLY_ERROR);
                }
                if (result != FVM_NOT_FOUND)
                {
                    return result;
                }
            }
        }
        return raise_error(script_.context, NativeReferenceError, "Lexical slot not found",
            FVM_AVM2_DEFINITION_MISSING_ERROR);
    }
    if ((id == NativeFont || loader_instance(script_.context, FontType, receiver)) &&
        font_arity(key, id == NativeFont) != FVM_AVM2_NO_METHOD)
    {
        return FontOperation(*this).call(receiver, key, count, args, out);
    }
    if (id == NativeDate)
    {
        return DateOperation(*this).static_method(key, count, args, out);
    }
    if (id == NativePoint || id == NativeBitmapData)
    {
        const Type type = id == NativePoint ? PointType : BitmapDataType;
        return BitmapOperation(*this).method(*receiver.object, type, key, count, args, out, true);
    }
    if (id == NativeMatrix3D && matrix3d_arity(key, true) != FVM_AVM2_NO_METHOD)
    {
        return Matrix3DOperation(*this).interpolate(0, count, args, out);
    }
    if (id == NativeUtils3D)
    {
        return call_utils3d(*this, script_, key, count, args, out);
    }
    if (id == NativeMath)
    {
        return call_math(key, count, args, out);
    }
    if (id == NativeString && core_name(key, "fromCharCode"))
    {
        return string_from_codes(count, args, out);
    }
    if (event_arity(script_.context, receiver, key) != FVM_AVM2_NO_METHOD)
    {
        return EventOperation(*this).call(*receiver.object, key, count, args, out);
    }
    if (loader_instance(script_.context, DisplayObjectType, receiver) && has_display_method(receiver.object, key, script_.movie.swf_version))
    {
        return DisplayOperation(*this).call(*receiver.object, key, count, args, out);
    }
    return FVM_NOT_FOUND;
}
