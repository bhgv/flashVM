/* Copyright (c) 2026 bhgv
 * EN: Camera owner-thread C entry points; included by camera.cpp.
 * RU: Функции C потока-владельца камеры; включаются из camera.cpp.
 */
/* [GC:] EN: Stage the name and optional movie permission before publishing the
 * new device in context. Old-source callbacks see the replacement's final scope.
 * RU: До публикации в context подготовить имя и разрешение movie. Обработчики
 * прежнего источника уже видят окончательные ограничения нового. */
static FVM_Result register_camera(FVM_Context *context, FVM_Object *movie, const char *name)
{
    if (!available(context))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        fvm_detail::string url;
        const FVM_Result permission = fvm_capture::permission(context, movie, url);
        if (permission != FVM_OK)
        {
            return permission;
        }
        FVM_Object *next = 0;
        if (name)
        {
            const size_t count = std::strlen(name);
            if (!count || count > FVM_AVM1_CAMERA_NAME_MAX_BYTES ||
                fvm_utf8_validate(name, count, 0) != FVM_UTF8_OK)
            {
                return FVM_INVALID_ARGUMENT;
            }
            FVM_Object *base = prototype(context);
            if (!base)
            {
                return FVM_NOT_FOUND;
            }
            FVM_Value label;
            FVM_Result result = fvm_value_string_bytes(&label, name, count);
            result = fvm_native_result(context, result, &label);
            if (result == FVM_OK)
            {
                result = create(context, base, label, &next);
            }
            if (result != FVM_OK)
            {
                return result;
            }
            state(context, next)->url.swap(url);
        }
        FVM_Object *previous = context->avm1_camera;
        context->avm1_camera = next;
        return revoke(context, previous);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See flashvm/avm1_camera.h. / См. flashvm/avm1_camera.h. */
extern "C" FVM_Result fvm_avm1_set_camera_source(FVM_Context *context, const char *name)
{
    return register_camera(context, 0, name);
}


/* [GC:] EN/RU: See flashvm/avm1_camera.h. / См. flashvm/avm1_camera.h. */
extern "C" FVM_Result fvm_avm2_set_camera_source_for_movie(FVM_Context *context,
    FVM_Object *movie, const char *name)
{
    return movie && name ? register_camera(context, movie, name) : FVM_INVALID_ARGUMENT;
}


/* [GC:] EN/RU: See flashvm/avm1_camera.h. / См. flashvm/avm1_camera.h. */
extern "C" FVM_Result fvm_avm1_camera_frame(FVM_Context *context, const FVM_MediaFrame *frame)
{
    if (!available(context))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *camera = context->avm1_camera;
    State *source = state(context, camera);
    if (!source)
    {
        return FVM_NOT_FOUND;
    }
    fvm_detail::vector<unsigned char> pixels;
    try
    {
        FVM_NativeCallGuard guard(context);
        if (frame)
        {
            if (!fvm_media_frame_valid(frame, FVM_MEDIA_VIDEO) ||
                frame->width > FVM_VIDEO_MAX_EXTENT || frame->height > FVM_VIDEO_MAX_EXTENT)
            {
                return FVM_INVALID_ARGUMENT;
            }
            const size_t row = frame->width * FVM_MEDIA_RGBA_BYTES_PER_PIXEL;
            pixels.resize(row * frame->height);
            for (size_t y = 0; y < frame->height; ++y)
            {
                std::memcpy(pixels.begin() + y * row, frame->data + y * frame->stride, row);
            }
            record_rate(*source, *frame);
        }
        else
        {
            reset_rate(*source);
            fvm_net::reset_camera(camera);
        }
        const bool was_muted = source->pixels.empty();
        const bool motion_changed = sample_motion(*source, frame, pixels);
        if (frame)
        {
            source->width = frame->width;
            source->height = frame->height;
        }
        source->pixels.swap(pixels);
        if (frame)
        {
            const FVM_Result sent = fvm_net::publish_frame(context, camera);
            if (sent != FVM_OK)
            {
                return sent;
            }
        }
        FVM_Result shown = show(context, camera, *source, was_muted);
        if (shown == FVM_OK && motion_changed)
        {
            shown = notify_motion(*camera, source->motion_active);
        }
        return shown;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See flashvm/avm1_camera.h. / См. flashvm/avm1_camera.h. */
extern "C" FVM_Result fvm_avm1_camera_take_mode(FVM_Context *context, FVM_AVM1CameraMode *out)
{
    if (!available(context) || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    State *camera = state(context, context->avm1_camera);
    if (!camera || !camera->mode_pending)
    {
        return FVM_NOT_FOUND;
    }
    *out = camera->mode;
    camera->mode_pending = false;
    reset_rate(*camera);
    return FVM_OK;
}


/* [GC:] EN/RU: See avm1_camera.h. / См. avm1_camera.h. */
extern "C" FVM_Result fvm_avm1_camera_take_cursor(FVM_Context *context, int *visible)
{
    if (!available(context) || !visible)
    {
        return FVM_INVALID_ARGUMENT;
    }
    State *camera = state(context, context->avm1_camera);
    if (!camera || !camera->cursor_pending)
    {
        return FVM_NOT_FOUND;
    }
    *visible = camera->cursor;
    camera->cursor_pending = false;
    return FVM_OK;
}
