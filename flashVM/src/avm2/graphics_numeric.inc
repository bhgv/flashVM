/* Copyright (c) 2027 bhgv
 * EN: Reject user conversions and normalize native defaults before touching a clip.
 * RU: Исключить пользовательские преобразования и подставить значения по умолчанию до записи в клип.
 */


/* EN: Reuse the versioned table for both callers. Long line styles may
 * coerce selectors or invoke guest code, so retain their ordinary path.
 * RU: Использовать одну таблицу версий для обоих путей. Длинные стили
 * линии могут вызывать скрипт при приведении параметров. */
static fvm_pen::Operation numeric_method(const PenMethod &method, size_t count)
{
    if (method.op == fvm_pen::Stroke)
    {
        if (count > FVM_GRAPHICS_STROKE_SCALARS)
        {
            return fvm_pen::None;
        }
        return count ? fvm_pen::Stroke : fvm_pen::NoStroke;
    }
    return method.op;
}


/* EN/RU: See graphics_numeric.hpp. / См. graphics_numeric.hpp. */
fvm_pen::Operation graphics_operation(const FVM_Value &key, size_t count, unsigned int version)
{
    if (count > FVM_GRAPHICS_NUMERIC_SLOTS || key.type != FVM_VALUE_STRING || !fvm_value_string_size(&key) ||
        !std::strchr("bcdelm", key.string[0]))
    {
        return fvm_pen::None;
    }
    const PenMethod *method = find(key, version);
    return method && count >= method->minimum && count <= method->maximum ?
        numeric_method(*method, count) : fvm_pen::None;
}


/* [GC:] EN/RU: See graphics_numeric.hpp. / См. graphics_numeric.hpp. */
bool prepare_graphics(const FVM_Object &clip, fvm_pen::Operation op, size_t count,
                      double (&values)[FVM_GRAPHICS_NUMERIC_SLOTS])
{
    if (op == fvm_pen::Fill || op == fvm_pen::Stroke)
    {
        const size_t color = op == fvm_pen::Fill ? 0 : 1;
        const size_t alpha = color + 1;
        const double rgb = values[color];
        if (!(rgb >= 0 && rgb <= FVM_GRAPHICS_MAX_UINT) || rgb != std::floor(rgb) ||
            (op == fvm_pen::Stroke && !(std::fabs(values[0]) <= DBL_MAX)))
        {
            return false;
        }
        const double opacity = count > alpha ? values[alpha] : 1;
        values[alpha] = opacity == opacity ? opacity * FVM_AVM2_DISPLAY_PERCENT : 0;
        if (!(std::fabs(values[alpha]) <= DBL_MAX))
        {
            return false;
        }
    }
    else
    {
        if (op == fvm_pen::Rounded)
        {
            double &height = values[FVM_GRAPHICS_CORNER_HEIGHT];
            if (count <= FVM_GRAPHICS_CORNER_HEIGHT || height != height)
            {
                height = values[FVM_GRAPHICS_CORNER_WIDTH];
            }
        }
        for (size_t i = 0; i < count; ++i)
        {
            if (!coordinate(values[i]))
            {
                return false;
            }
        }
    }
    return fvm_pen::bound(clip, op);
}


/* [GC:] EN: Borrow already numeric boxed arguments. Preserve the original
 * conversion order for all other tags and publish void after success only.
 * RU: Прочитать готовые числа из args. Для других типов сохранить порядок
 * преобразований. Записать void в out только при успехе. */
static bool boxed_graphics(FVM_Object &clip, fvm_pen::Operation op, size_t count,
                           const FVM_Value *args, FVM_Value &out, FVM_Result &status)
{
    if (op == fvm_pen::None)
    {
        return false;
    }
    double v[FVM_GRAPHICS_NUMERIC_SLOTS] = {};
    for (size_t i = 0; i < count; ++i)
    {
        if (args[i].type != FVM_VALUE_NUMBER || args[i].metatable)
        {
            return false;
        }
        v[i] = args[i].number;
    }
    if (!prepare_graphics(clip, op, count, v))
    {
        return false;
    }
    status = numeric_graphics(clip, op, v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7]);
    if (status == FVM_OK)
    {
        fvm_value_undefined(&out);
    }
    return true;
}
