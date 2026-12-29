/* Copyright (c) 2026 bhgv
 * [GC:] EN: Dispatch native Stage and DisplayObject reads using the current script and receiver.
 * RU: Направлять нативное чтение Stage и DisplayObject с учётом сценария и получателя.
 */


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
FVM_Result read_display_member(Script &script, const FVM_Value &receiver, const FVM_Value &name,
                               bool methods, FVM_Value &out)
{
    if (load_name(name, "bytes") && loader_instance(script.context, LoaderInfoType, receiver))
    {
        return read_loader_bytes(script, *receiver.object, out);
    }
    const FVM_Result builtin = read_loader(script.context, receiver, name, out);
    if (builtin != FVM_NOT_FOUND)
    {
        return builtin;
    }
    if (methods)
    {
        const size_t arity = event_arity(script.context, receiver, name);
        if (arity != FVM_AVM2_NO_METHOD)
        {
            return bind_core_method(script, receiver, name, arity, out);
        }
    }
    if (!loader_instance(script.context, DisplayObjectType, receiver))
    {
        return FVM_NOT_FOUND;
    }
    if (is_stage(script.context, receiver))
    {
        if (load_name(name, "textSnapshot"))
        {
            return raise_error(script.context, NativeIllegalOperationError, "Stage does not support textSnapshot",
                FVM_AVM2_DISPLAY_STAGE_UNIMPLEMENTED);
        }
        const FVM_Result result = read_stage(*receiver.object, script.root, name, out);
        if (result != FVM_NOT_FOUND)
        {
            return result;
        }
        if (load_name(name, "contentsScaleFactor") || load_name(name, "browserZoomFactor"))
        {
            return raise_error(script.context, NativeReferenceError, "Stage scale is unavailable",
                FVM_AVM2_SEALED_READ_ERROR);
        }
        if (stage_document(*receiver.object) &&
            (spatial_display_property(name, script.movie.swf_version) ||
             display_property(name, false) != FVM_AVM1_PROPERTY_COUNT || load_name(name, "blendMode") ||
             load_name(name, "cacheAsBitmap") || load_name(name, "contextMenu") || load_name(name, "filters") ||
             load_name(name, "mask") || load_name(name, "transform") || viewport_property(name) ||
             input_property(name, receiver.object)))
        {
            return get_display_property(script.context, receiver.object, name, false, script.work, out, script.movie.swf_version);
        }
        const size_t arity = methods ? display_arity(receiver.object, name, script.movie.swf_version) : FVM_AVM2_NO_METHOD;
        return arity == FVM_AVM2_NO_METHOD ? FVM_NOT_FOUND : bind_core_method(script, receiver, name, arity, out);
    }
    const bool timeline = display_matches(receiver.object, MovieClipType);
    if (has_display_property(receiver.object, name, timeline, script.movie.swf_version))
    {
        return get_display_property(script.context, receiver.object, name, timeline, script.work, out, script.movie.swf_version);
    }
    if (methods)
    {
        const size_t arity = display_arity(receiver.object, name, script.movie.swf_version);
        if (arity != FVM_AVM2_NO_METHOD)
        {
            return bind_core_method(script, receiver, name, arity, out);
        }
    }
    return FVM_NOT_FOUND;
}
