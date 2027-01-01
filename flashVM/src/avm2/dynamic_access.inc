/* Copyright (c) 2026 bhgv
 * [GC:] EN: Read and write computed AVM2 public names with receiver-specific dispatch.
 * RU: Читать и записывать вычисляемые публичные имена AVM2 с учётом получателя.
 */


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::access_late(const FVM_Value &receiver, const FVM_Value &key, const FVM_Value *assigned,
                                   FVM_Value &out)
{
    const FVM_Result checked = check_property_receiver(receiver, &key);
    if (checked != FVM_OK)
    {
        return checked;
    }
    const FVM_AVM2Movie &movie = script_.movie;
    FVM_Context *context = script_.context;
    if (!assigned && lease_function_member(context, receiver, key) == FunctionLength)
    {
        return function_length(receiver.object, out);
    }
    if (key.type == FVM_VALUE_NUMBER && !key.metatable &&
        (!assigned || (assigned->type == FVM_VALUE_NUMBER && !assigned->metatable)) &&
        numeric_sequence(context, receiver))
    {
        const double *slot = assigned ? sequence_write(receiver.object, key.number, assigned->number) :
            sequence_read(receiver.object, key.number);
        if (slot)
        {
            if (!assigned)
            {
                fvm_value_number(&out, *slot);
            }
            return FVM_OK;
        }
    }
    if (VectorValue *vector = vector_value(context, receiver))
    {
        FVM_Value name = key;
        const FVM_Result result = coerce_operand(name, StringType, FVM_AVM2_NO_CLASS, true);
        if (result != FVM_OK)
        {
            return result;
        }
        return assigned ? VectorOperation(*this).write(*vector, name, *assigned) :
            read_core_property(receiver, name, out);
    }
    if (dictionary_value(context, receiver))
    {
        bool present = false;
        return assigned ? dictionary_write(*receiver.object, key, *assigned) :
            dictionary_read(*receiver.object, key, out, present);
    }
    if (xml_value(context, receiver))
    {
        XmlName name;
        const FVM_Result converted = XmlOperation(*this).selection_name(key, false, name, true);
        if (converted != FVM_OK)
        {
            return converted;
        }
        if (assigned)
        {
            return XmlOperation(*this).update_selection(*receiver.object, name, assigned, out);
        }
        return xml_select(*receiver.object, name, false, script_.work, out);
    }
    if (!assigned && url_variables(context, receiver))
    {
        FVM_Value name = key;
        const FVM_Result result = coerce_operand(name, StringType, FVM_AVM2_NO_CLASS, true);
        if (result != FVM_OK)
        {
            return result;
        }
        const FVM_Result member = read_core_property(receiver, name, out);
        return member == FVM_NOT_FOUND ? get_native(context, receiver, name, out) : member;
    }
    if (proxy_receiver(movie, receiver) && library_value_id(context, key) == NativeQName)
    {
        const FVM_Value uri = load_slot(key.object, LibraryFirst);
        if (fvm_value_string_size(&uri))
        {
            return ProxyOperation(*this).call(receiver, assigned ? ProxySet : ProxyGet, key, assigned ? 1 : 0, assigned, out);
        }
    }
    if (library_value_id(context, receiver) == NativeProxy)
    {
        return ProxyOperation(*this).call(receiver, assigned ? ProxySet : ProxyGet, key, assigned ? 1 : 0, assigned, out);
    }
    const GlobalNative builtin = builtin_class_id(context, receiver);
    if (!assigned && core_name(key, "prototype"))
    {
        const FVM_Result prototype = read_native_prototype(script_, receiver, key, out);
        if (prototype != FVM_NOT_FOUND)
        {
            return prototype;
        }
    }
    if (library_value_id(context, receiver) != NoNative || library_class(builtin) ||
        builtin == NativeXml || builtin == NativeVector3D || builtin == NativeOrientation3D)
    {
        FVM_Value name = key;
        const FVM_Result result = coerce_operand(name, StringType, FVM_AVM2_NO_CLASS, true);
        if (result != FVM_OK || !assigned)
        {
            return result == FVM_OK ? read_core_property(receiver, name, out) : result;
        }
        const FVM_Result written = write_library_member(context, receiver, name, *assigned);
        return written == FVM_NOT_FOUND ? protect_core_constant(context, receiver, name) : written;
    }
    if (record_value_id(context, receiver) != NoNative)
    {
        FVM_Value name = key;
        const FVM_Result result = coerce_operand(name, StringType, FVM_AVM2_NO_CLASS, true);
        return result != FVM_OK ? result : assigned ?
            write_record(context, receiver, name, *assigned) : read_core_property(receiver, name, out);
    }
    if (loader_instance(context, URLRequestType, receiver))
    {
        FVM_Value name = key;
        const FVM_Result result = coerce_operand(name, StringType, FVM_AVM2_NO_CLASS, true);
        return result != FVM_OK ? result : assigned ?
            write_loader(context, receiver, name, *assigned) : read_loader(context, receiver, name, out);
    }
    if (loader_instance(context, TextFormatType, receiver))
    {
        FVM_Value name = key;
        const FVM_Result result = coerce_operand(name, StringType, FVM_AVM2_NO_CLASS, true);
        return result != FVM_OK ? result : assigned ?
            TextOperation(*this).write_format(*receiver.object, name, *assigned) :
            read_text_format(*receiver.object, name, out);
    }
    FVM_Object *date = fvm_date_calendar::native(context, receiver);
    ProjectionData *camera = projection_value(context, receiver);
    Matrix3DData *matrix3d = matrix3d_value(context, receiver);
    FVM_Object *spatial = vector3d_value(context, receiver);
    FVM_Object *matrix = matrix_value(context, receiver);
    FVM_Object *transform = transform_target(context, receiver);
    FVM_Object *timer = timer_value(context, receiver);
    const Type bitmap = bitmap_value_type(context, receiver);
    const GlobalNative filter = filter_value_id(context, receiver);
    if (date || camera || matrix3d || spatial || matrix || transform || timer || bitmap != AnyType || filter != NoNative ||
        graphics_owner(context, receiver) || regex_pattern(context, receiver) || byte_array(context, receiver))
    {
        FVM_Value name = key;
        const FVM_Result status = coerce_operand(name, StringType, FVM_AVM2_NO_CLASS, true);
        if (status != FVM_OK)
        {
            return status;
        }
        if (!assigned)
        {
            const FVM_Result read = read_core_property(receiver, name, out);
            if (read == FVM_NOT_FOUND && graphics_owner(context, receiver))
            {
                return read_object_property(script_, receiver, name, out);
            }
            return read == FVM_NOT_FOUND && timer ? read_display_member(script_, receiver, name, true, out) : read;
        }
        if (date)
        {
            return DateOperation(*this).write(*date, name, *assigned);
        }
        if (camera)
        {
            return ProjectionOperation(*this).write(*receiver.object, name, *assigned);
        }
        if (matrix3d)
        {
            return Matrix3DOperation(*this).write(*receiver.object, name, *assigned);
        }
        if (spatial)
        {
            return Vector3DOperation(*this).write(*spatial, name, *assigned);
        }
        if (matrix)
        {
            return MatrixOperation(*this).write(*matrix, name, *assigned);
        }
        if (transform)
        {
            return write_transform(*receiver.object, *transform, name, *assigned, script_.movie.swf_version);
        }
        if (timer)
        {
            return TimerOperation(*this).write(*timer, name, *assigned);
        }
        if (bitmap != AnyType)
        {
            return BitmapOperation(*this).write(*receiver.object, name, *assigned);
        }
        if (filter != NoNative)
        {
            return write_filter(*receiver.object, filter, name, *assigned);
        }
        if (graphics_owner(context, receiver))
        {
            return raise_error(context, NativeReferenceError, "Cannot assign Graphics property", FVM_AVM2_SEALED_WRITE_ERROR);
        }
        ByteArray *bytes = byte_array(context, receiver);
        return bytes ? ByteArrayOperation(*this).write(*bytes, name, *assigned) :
            RegexOperation(*this).write(receiver, name, *assigned);
    }
    if (assigned && (builtin != NoNative || loader_instance(context, FontType, receiver)))
    {
        FVM_Value name = key;
        const FVM_Result status = coerce_operand(name, StringType, FVM_AVM2_NO_CLASS, true);
        if (status != FVM_OK)
        {
            return status;
        }
        if (builtin == NativeByteArray && core_name(name, "defaultObjectEncoding"))
        {
            return ByteArrayOperation(*this).write_default_encoding(*receiver.object, *assigned);
        }
        const FVM_Result member = protect_core_constant(context, receiver, name);
        if (member != FVM_NOT_FOUND)
        {
            return member;
        }
        if (builtin != NoNative)
        {
            return late_native(script_, receiver, name, assigned, out);
        }
    }
    if (!assigned && array_receiver(context, receiver) && !array_instance_fields(receiver.object))
    {
        FVM_Value name = key;
        const FVM_Result converted = coerce(context, name, StringType, true);
        if (converted != FVM_OK)
        {
            return converted;
        }
        FVM_Result member = read_core_property(receiver, name, out);
        if (member == FVM_NOT_FOUND)
        {
            member = read_object_property(script_, receiver, name, out);
        }
        return member == FVM_NOT_FOUND ? get_native(context, receiver, name, out) : member;
    }
    if (!assigned && (builtin != NoNative || receiver.type == FVM_VALUE_STRING ||
        receiver.type == FVM_VALUE_NUMBER || receiver.type == FVM_VALUE_BOOLEAN ||
        loader_instance(context, FontType, receiver)))
    {
        FVM_Value name = key;
        const FVM_Result converted = coerce_operand(name, StringType, FVM_AVM2_NO_CLASS, true);
        if (converted != FVM_OK)
        {
            return converted;
        }
        const FVM_Result read = read_core_property(receiver, name, out);
        if (read == FVM_NOT_FOUND && receiver.type == FVM_VALUE_OBJECT)
        {
            return late_native(script_, receiver, name, 0, out);
        }
        return read;
    }
    const size_t klass = class_index(movie, receiver);
    const Instance target = klass == FVM_AVM2_NO_CLASS ? instance(movie, receiver) : Instance();
    if (klass == FVM_AVM2_NO_CLASS && !target.storage)
    {
        const FVM_Result foreign = access_foreign_member(script_, receiver, key, assigned, available_, depth_ + 1, out);
        if (foreign != FVM_NOT_FOUND)
        {
            return foreign;
        }
        if (loader_instance(context, EventDispatcherType, receiver) || loader_instance(context, EventType, receiver))
        {
            FVM_Value name = key;
            const FVM_Result converted = coerce_operand(name, StringType, FVM_AVM2_NO_CLASS, true);
            if (converted != FVM_OK)
            {
                return converted;
            }
            const bool timeline = display_matches(receiver.object, MovieClipType);
            if (!assigned)
            {
                const FVM_Result read = read_display_member(script_, receiver, name, true, out);
                if (read != FVM_NOT_FOUND)
                {
                    return read;
                }
            }
            else if (loader_instance(context, EventType, receiver) ||
                     receiver.object->resource_kind == FVM_RESOURCE_AVM2_EVENT_DISPATCHER)
            {
                const FVM_Result written = write_loader(context, receiver, name, *assigned);
                if (written != FVM_NOT_FOUND)
                {
                    return written;
                }
            }
            else if (is_stage(context, receiver))
            {
                return write_stage(*receiver.object, script_.root, name, *assigned, script_.work, available_, depth_ + 1, script_.movie.swf_version);
            }
            else if (has_display_property(receiver.object, name, timeline, script_.movie.swf_version))
            {
                return bitmap_display_property(name) && display_matches(receiver.object, BitmapType) ?
                    BitmapOperation(*this).write(*receiver.object, name, *assigned) :
                    TextOperation(*this).write_display(*receiver.object, name, timeline, *assigned);
            }
        }
        if (!assigned && key.type == FVM_VALUE_STRING && instance_domain(context, receiver))
        {
            const FVM_Result object_method = read_object_property(script_, receiver, key, out);
            if (object_method != FVM_NOT_FOUND)
            {
                return object_method;
            }
        }
        return late_native(script_, receiver, key, assigned, out);
    }
    FVM_Value name = key;
    FVM_Result status = coerce(context, name, StringType, true);
    if (status != FVM_OK)
    {
        return status;
    }
    if (target.storage)
    {
        status = access_foreign_member(script_, receiver, name, assigned, available_, depth_ + 1, out);
        if (status != FVM_NOT_FOUND)
        {
            return status;
        }
    }
    const TraitKey public_key = {movie.public_namespace, name.string, fvm_value_string_size(&name)};
    const MemberAccess access = assigned ? WriteMember : ReadMember;
    const ClassMember *member = target.storage ?
        inherited_public_member(movie, target.index, public_key, access) :
        static_member(movie, klass, method_.lexical_class, public_key, access);
    if (member)
    {
        FVM_Object *storage = target.storage ? target.storage : receiver.object;
        return assigned ? write_member(*member, receiver, storage, *assigned, false) :
            read_member(*member, receiver, storage, out);
    }
    if (!target.storage)
    {
        return FVM_NOT_FOUND;
    }
    const bool display = loader_instance(context, DisplayObjectType, receiver);
    const bool clip = display_matches(receiver.object, MovieClipType);
    if (!assigned && (display || event_constructor(movie.classes[target.index].base)))
    {
        status = read_display_member(script_, receiver, name, true, out);
        if (status != FVM_NOT_FOUND)
        {
            return status;
        }
    }
    else if (display && has_display_property(receiver.object, name, clip, script_.movie.swf_version))
    {
        return TextOperation(*this).write_display(*receiver.object, name, clip, *assigned);
    }
    if (assigned && loader_instance(context, EventType, receiver))
    {
        status = write_loader(context, receiver, name, *assigned);
        if (status != FVM_NOT_FOUND)
        {
            return status;
        }
    }
    if (inherited_public_member(movie, target.index, public_key, AnyMember))
    {
        return raise_error(context, NativeReferenceError, "Property access is prohibited", assigned ? FVM_AVM2_READ_ONLY_ERROR : FVM_AVM2_WRITE_ONLY_ERROR);
    }
    if (movie.classes[target.index].base == NativeProxy)
    {
        return ProxyOperation(*this).call(receiver, assigned ? ProxySet : ProxyGet, key, assigned ? 1 : 0, assigned, out);
    }
    if (!assigned)
    {
        status = read_object_property(script_, receiver, name, out);
        if (status != FVM_NOT_FOUND)
        {
            return status;
        }
    }
    const bool array = array_instance_fields(receiver.object) != 0;
    const bool sealed = movie.classes[target.index].sealed;
    if (array)
    {
        if (assigned)
        {
            return write_array_subclass(receiver, key, name, *assigned, sealed);
        }
        status = read_core_property(receiver, name, out);
        return status == FVM_NOT_FOUND ? read_array_subclass(script_.work, receiver, name, sealed, out) : status;
    }
    if (sealed)
    {
        return assigned ? raise_error(context, NativeReferenceError, "Cannot create property on sealed instance",
            FVM_AVM2_SEALED_WRITE_ERROR) : raise_error(context, NativeReferenceError, "Property not found",
            FVM_AVM2_SEALED_READ_ERROR);
    }
    if (assigned)
    {
        return write_dynamic(context, target.storage, name, *assigned);
    }
    status = read_dynamic(target.storage, name, out);
    return status == FVM_NOT_FOUND ? FVM_OK : status;
}
