/* Copyright (c) 2027 bhgv
 * EN: Convert fill and line options and publish the current style.
 * RU: Преобразовать параметры заливки и линии, установить текущий стиль.
 */


/* Fill the current value. */
FVM_Result fill(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *data = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    double rgb = 0, alpha = 100;
    r = args(c, n, a, 0, 0, rgb);
    if (r != FVM_OK)
    {
        return r;
    }
    r = args(c, n, a, 1, 100, alpha);
    if (r != FVM_OK)
    {
        return r;
    }

    /* Computation / Вычисление и обновление состояния. */
    fvm_movieclip_storage::set_solid_fill(*data, packed_rgb(rgb), alpha);
    fvm_value_undefined(out);
    return FVM_OK;
}


/* Fill end. */
FVM_Result end_fill(FVM_Context *, FVM_Object *o, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *data = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }

    /* Computation / Вычисление и обновление состояния. */
    fvm_movieclip_storage::end_current_fill(*data);
    fvm_value_undefined(out);
    return FVM_OK;
}


/* Read an optional line scalar; explicit undefined retains the documented default. */
FVM_Result line_number(FVM_Context *c, unsigned n, const FVM_Value *a, unsigned index, double fallback, double &out)
{
    if (index >= n || a[index].type == FVM_VALUE_UNDEFINED)
    {
        out = fallback;
        return FVM_OK;
    }
    return args(c, n, a, index, fallback, out);
}


/* [GC:] Coerce supported SWF8 line options before publishing any new current style.
 * SWF1-7 ignore extra arguments without invoking their conversion callbacks. */
FVM_Result line_options(FVM_Context *c, unsigned n, const FVM_Value *a,
    FVM_LineStyle &style)
{
    if (c->swf_loaded && c->swf_info.version < FVM_LINE_STYLE_EXTRA_MIN_VERSION)
    {
        return FVM_OK;
    }
    if (n > FVM_LINE_STYLE_HINTING && a[FVM_LINE_STYLE_HINTING].type != FVM_VALUE_UNDEFINED)
    {
        FVM_Value hint;
        FVM_Result r = fvm_exec_to_boolean(c, a + FVM_LINE_STYLE_HINTING, &hint);
        if (r != FVM_OK)
        {
            return r;
        }
        style.hint = hint.boolean != 0;
    }
    const unsigned indices[] = {FVM_LINE_STYLE_SCALE, FVM_LINE_STYLE_CAP, FVM_LINE_STYLE_JOIN};
    for (unsigned i = 0; i < sizeof(indices) / sizeof(indices[0]); ++i)
    {
        unsigned index = indices[i];
        if (n <= index || a[index].type == FVM_VALUE_UNDEFINED)
        {
            continue;
        }
        FVM_Value option;
        FVM_Result r = fvm_value_to_string(c, a + index, &option);
        if (r != FVM_OK)
        {
            return r;
        }
        r = fvm_line_selector(index, option, style);
        if (r != FVM_OK)
        {
            return r;
        }
        if (index == FVM_LINE_STYLE_JOIN && style.join == FVM_STROKE_JOIN_MITER)
        {
            r = line_number(c, n, a, FVM_LINE_STYLE_MITER_LIMIT, FVM_STROKE_MITER_DEFAULT_LIMIT, style.miter);
            if (r != FVM_OK)
            {
                return r;
            }
        }
    }
    return FVM_OK;
}


/* [GC:] Stage current line scalars and optional selectors, then publish with one map swap.
 * Completed paths retain their previous paint and descriptor edges on every outcome. */
FVM_Result line_style(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)
{
    FVM_Object *data = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    FVM_LineStyle style;
    style.enabled = n && a[FVM_LINE_STYLE_WIDTH].type != FVM_VALUE_UNDEFINED;
    double rgb = 0;
    if (style.enabled)
    {
        r = line_number(c, n, a, FVM_LINE_STYLE_WIDTH, 0, style.width);
        if (r == FVM_OK)
        {
            r = line_number(c, n, a, FVM_LINE_STYLE_RGB, 0, rgb);
        }
        if (r == FVM_OK)
        {
            r = line_number(c, n, a, FVM_LINE_STYLE_ALPHA, 100, style.alpha);
        }
        if (r == FVM_OK)
        {
            r = line_options(c, n, a, style);
        }
        if (r != FVM_OK)
        {
            return r;
        }
    }
    /* [GC:] EN: Publish only after every script coercion has completed.
     * RU: Публиковать только после завершения всех приведений скрипта. */
    style.rgb = packed_rgb(rgb);
    fvm_movieclip_line_style(*data, style);
    fvm_value_undefined(out);
    return FVM_OK;
}
