/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bind the AS3 viewport and background to the native display object.
 * RU: Привязать область показа и фон AS3 к нативному объекту сцены.
 */


/* EN: Match the new property names for both typed and dynamic access.
 * RU: Распознать свойства в типизированном и динамическом доступе. */
const fvm_detail::string *viewport_property(const FVM_Value &name)
{
    using namespace fvm_movieclip_viewport;
    if (load_name(name, "scrollRect"))
    {
        return &Scroll;
    }
    return load_name(name, "opaqueBackground") ? &Background : 0;
}


/* [GC:] EN: Construct a detached typed Rectangle from four numbers.
 * RU: Создать отдельный типизированный Rectangle из четырёх чисел. */
FVM_Result copy_viewport(FVM_Context *context, const double *rect, FVM_Value &out)
{
    FVM_Value args[4];
    for (unsigned int i = 0; i < sizeof(args) / sizeof(*args); ++i)
    {
        fvm_value_number(args + i, rect[i]);
    }
    FVM_Object *object = 0;
    const FVM_Result result = fvm_construct(context, "flash.geom.Rectangle", 4, args, &object);
    out = fvm_movieclip_storage::object(object);
    return result;
}


/* [GC:] EN: Copy the getter result so mutation cannot bypass the setter.
 * RU: Копировать результат геттера, чтобы изменения не обходили сеттер. */
FVM_Result read_viewport(FVM_Object &clip, const fvm_detail::string &key, FVM_Value &out)
{
    FVM_Object *data = 0;
    const FVM_Result result = fvm_movieclip_storage::state(&clip, data);
    if (result != FVM_OK)
    {
        return result;
    }
    out = fvm_movieclip_viewport::value(*data, key);
    double rect[4];
    return &key == &fvm_movieclip_viewport::Scroll && fvm_movieclip_viewport::rectangle(*data, rect) ?
        copy_viewport(clip.owner, rect, out) : FVM_OK;
}


/* [GC:] EN: Validate and copy the supplied viewport or RGB color before requesting redraw.
 * RU: Проверить и скопировать область или цвет RGB перед запросом отрисовки. */
FVM_Result write_viewport(FVM_Object &clip, const fvm_detail::string &key, FVM_Value next)
{
    FVM_Context *context = clip.owner;
    FVM_NativeCallGuard guard(context);
    FVM_Object *data = 0;
    FVM_Result result = fvm_movieclip_storage::state(&clip, data);
    if (result == FVM_OK && &key == &fvm_movieclip_viewport::Scroll)
    {
        result = coerce(context, next, RectangleType);
        if (result == FVM_OK && next.type != FVM_VALUE_NULL)
        {
            const char *const fields[] = {"x", "y", "width", "height"};
            double rect[4];
            result = fvm_geometry_detail::numbers(context, next.object, fields, 4, rect);
            for (unsigned int i = 0; result == FVM_OK && i < sizeof(rect) / sizeof(*rect); ++i)
            {
                if (!(std::fabs(rect[i]) <= FVM_MOVIECLIP_MAX_DRAW_COORDINATE))
                {
                    return raise_error(context, NativeArgumentError, "Invalid scroll rectangle", 2004);
                }
                rect[i] = std::floor(rect[i] + 0.5);
            }
            if (result == FVM_OK)
            {
                result = copy_viewport(context, rect, next);
            }
        }
    }
    else if (result == FVM_OK && next.type != FVM_VALUE_NULL && next.type != FVM_VALUE_UNDEFINED)
    {
        result = coerce(context, next, UIntType);
        if (result == FVM_OK)
        {
            fvm_value_number(&next, static_cast<unsigned long>(next.number) & FVM_MOVIECLIP_VIEWPORT_RGB_MASK);
        }
    }
    if (result == FVM_OK)
    {
        if (next.type == FVM_VALUE_UNDEFINED)
        {
            next = fvm_movieclip_storage::object(0);
        }
        data->properties[key] = next;
        if (&key == &fvm_movieclip_viewport::Scroll)
        {
            fvm_pointer::geometry(clip);
        }
        result = fvm_stage_request_update(context);
    }
    return result;
}
