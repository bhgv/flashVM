/* Copyright (c) 2026 bhgv
 * EN: Keep the AVM1 versions of Date field projections and mutations.
 * RU: Хранить версии AVM1 для вычисления и изменения полей Date.
 */

/* Compute and return date. */
bool date(FVM_Object *o)
{
    return o && o->resource_kind == DATE_OBJECT && o->resource_result_valid &&
           o->resource_result.type == FVM_VALUE_NUMBER;
}


/* Compute and return number arg. */
FVM_Result number_arg(FVM_Context *c, unsigned int n, const FVM_Value *a, unsigned int i, double fallback, double &v)
{
    if (i >= n)
    {
        v = fallback;
        return FVM_OK;
    }
    FVM_Result r = fvm_value_to_number(c, a + i, &v);
    if (r == FVM_OK && finite(v))
    {
        v = integer(v);
    }
    return r;
}


/* Compute and return value. */
FVM_Result value(FVM_Context *, FVM_Object *o, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    if (!date(o))
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = o->resource_result;
    return FVM_OK;
}


/* Read the Flash hour projection, including its half-millisecond boundary rule. */
double loaded_hours(double time)
{
    double hour = std::fmod(std::floor((time + 0.5) / 3600000.0), 24.0);
    return hour < 0 ? hour + 24.0 : hour;
}


/* Read integer milliseconds using truncation before negative remainder normalization. */
double loaded_milliseconds(double time)
{
    int millisecond = (int)std::fmod(time, 1000.0);
    return millisecond < 0 ? millisecond + 1000 : millisecond;
}


/* Read the current value. */
FVM_Result get(FVM_Context *c, FVM_Object *o, FVM_Value *out, int field, bool utc)
{
    if (!date(o))
    {
        return FVM_INVALID_ARGUMENT;
    }
    double t = o->resource_result.number;
    if (!finite(t))
    {
        fvm_value_number(out, invalid());
        return FVM_OK;
    }
    double east = 0;
    if (!utc && !fvm_port_calendar_offset(t, &east))
    {
        return FVM_UNSUPPORTED;
    }

    /* Initialization / Инициализация локального состояния. */
    Fields f = split(t + east * 60000);
    double v = field == 0   ? f.year
               : field == 1 ? f.month
               : field == 2 ? f.day
               : field == 3 ? f.hour
               : field == 4 ? f.minute
               : field == 5 ? f.second
               : field == 6 ? f.ms
               : field == 7 ? f.weekday
               : field == 8 ? f.year - 1900
                            : -east;
    if (c->swf_loaded && field == 3)
    {
        v = loaded_hours(t + east * 60000);
    }
    else if (c->swf_loaded && field == 6)
    {
        v = loaded_milliseconds(t + east * 60000);
    }
    fvm_value_number(out, v);
    return FVM_OK;
}

#define GET(name, field, utc)                                                                                          \
    FVM_Result name(FVM_Context *c, FVM_Object *o, unsigned int, const FVM_Value *, FVM_Value *out, void *)            \
    {                                                                                                                  \
        return get(c, o, out, field, utc);                                                                             \
    }
GET(get_year, 0, false)
GET(get_month, 1, false)
GET(get_date, 2, false)
GET(get_hours, 3, false)
GET(get_minutes, 4, false)
GET(get_seconds, 5, false)
GET(get_milliseconds, 6, false)
GET(get_day, 7, false)
GET(get_old_year, 8, false)
GET(get_offset, 9, false)
GET(get_utc_year, 0, true)
GET(get_utc_month, 1, true)
GET(get_utc_date, 2, true)
GET(get_utc_hours, 3, true)
GET(get_utc_minutes, 4, true)
GET(get_utc_seconds, 5, true)
GET(get_utc_ms, 6, true)
GET(get_utc_day, 7, true)
GET(get_utc_old_year, 8, true)
#undef GET


/* Update the current value. */
FVM_Result set(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *out, int field, bool utc)
{
    if (!date(o))
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    double t = o->resource_result.number, east = 0;
    bool valid = finite(t);
    if (!valid && field != 0 && field != 8)
    {
        fvm_value_number(out, invalid());
        return FVM_OK;
    }
    if (!valid)
    {
        t = 0;
    }
    if (valid && !utc && !fvm_port_calendar_offset(t, &east))
    {
        return FVM_UNSUPPORTED;
    }

    /* Initialization / Инициализация локального состояния. */
    Fields f = split(t + east * 60000);
    /* Loaded time setters retain the same hour/millisecond projections as getters.
     * Calendar setters preserve the original time-within-day path instead. */
    if (c->swf_loaded && field >= 3 && field <= 6)
    {
        f.hour = loaded_hours(t + east * 60000);
        f.ms = loaded_milliseconds(t + east * 60000);
    }
    double *slots[] = {&f.year, &f.month, &f.day, &f.hour, &f.minute, &f.second, &f.ms};
    unsigned int start = field == 8 ? 0 : (unsigned int)field;
    unsigned int count = field == 0 ? 3 : field == 1 ? 2 : field == 2 || field == 6 || field == 8 ? 1 : 7 - start;
    FVM_Value missing;
    fvm_value_undefined(&missing);
    for (unsigned int i = 0; i < count; ++i)
    {
        if (i && i >= n)
        {
            break;
        }
        double v = 0;
        /* Minute bounds must be checked before the general integer projection. */
        FVM_Result r = c->swf_loaded && field == 4 ? fvm_value_to_number(c, n ? a + i : &missing, &v)
                                                   : number_arg(c, n ? n : 1, n ? a : &missing, i, 0, v);
        if (r != FVM_OK)
        {
            return r;
        }
        /* Loaded setMonth treats a NaN month as January, including missing input.
         * Other components and infinities retain the ordinary invalid-date rule. */
        if (c->swf_loaded && field == 1 && !i && v != v)
        {
            v = 0;
        }
        if (c->swf_loaded && field == 4)
        {
            v = minute_component(v);
        }
        if (!finite(v))
        {
            o->resource_result.number = invalid();
            *out = o->resource_result;
            return FVM_OK;
        }
        if (field == 8 && v >= 0 && v <= 99)
        {
            v += 1900;
        }
        *slots[start + i] = v;
    }

    /* The minute-setter rule also applies to retained seconds/milliseconds. */
    if (c->swf_loaded && field == 4)
    {
        f.minute = minute_component(f.minute);
        f.second = minute_component(f.second);
        f.ms = minute_component(f.ms);
    }

    /* Initialization / Инициализация локального состояния. */
    double result = 0;
    FVM_Result r = FVM_OK;
    if (c->swf_loaded && valid && (field <= 2 || field == 8))
    {
        /* Calendar setters retain signed time-within-day through SWF7;
         * SWF8 normalizes that remainder into the nonnegative day range. */
        double remainder = std::fmod(t + east * 60000.0, 86400000.0);
        if (c->swf_info.version > FVM_SWF_VERSION_7 && remainder < 0)
        {
            remainder += 86400000.0;
        }
        double projected = days(f.year, f.month, f.day) * 86400000.0 + remainder;
        result = clip(projected);
        if (finite(result))
        {
            result = std::floor(projected);
            if (!utc)
            {
                r = normalized_utc(split(result), result);
            }
        }
    }
    else if (utc)
    {
        result = clip(make(f));
    }
    else
    {
        r = normalized_utc(f, result);
    }
    if (r != FVM_OK)
    {
        return r;
    }

    /* Computation / Вычисление и обновление состояния. */
    o->resource_result.number = result;
    *out = o->resource_result;
    return FVM_OK;
}

#define SET(name, field, utc)                                                                                          \
    FVM_Result name(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)         \
    {                                                                                                                  \
        return set(c, o, n, a, out, field, utc);                                                                       \
    }
SET(set_year, 0, false)
SET(set_month, 1, false)
SET(set_date, 2, false)
SET(set_hours, 3, false)
SET(set_minutes, 4, false)
SET(set_seconds, 5, false)
SET(set_milliseconds, 6, false)
SET(set_old_year, 8, false)
SET(set_utc_year, 0, true)
SET(set_utc_month, 1, true)
SET(set_utc_date, 2, true)
SET(set_utc_hours, 3, true)
SET(set_utc_minutes, 4, true)
SET(set_utc_seconds, 5, true)
SET(set_utc_ms, 6, true)
#undef SET


/* Update time. */
FVM_Result set_time(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)
{
    if (!date(o))
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    double t = invalid();
    FVM_Result r = n ? fvm_value_to_number(c, a, &t) : FVM_OK;
    if (r == FVM_OK)
    {
        double projected = clip(t);
        /* Loaded TimeClip floors negative fractions; host callers retain truncation. */
        if (c->swf_loaded && finite(projected))
        {
            projected = std::floor(t);
        }
        o->resource_result.number = projected;
        *out = o->resource_result;
    }
    return r;
}
