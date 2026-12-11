/* Copyright (c) 2026 bhgv
 * EN: Register the AVM1 Date prototype callbacks and project their arguments.
 * RU: Регистрировать функции прототипа Date в AVM1 и преобразовывать их аргументы.
 */

/* Define Method struct and its representation. */
struct Method
{
    const char *name;
    FVM_NativeFunction callback;
};


/* Convert the shared Date operand prefix once, stopping at undefined or seven values. */
FVM_Result
project_arguments(FVM_Context *c, unsigned int count, const FVM_Value *args, FVM_Value *numbers, unsigned int &used)
{
    used = 0;
    while (used < count && used < FVM_DATE_ARGUMENT_LIMIT && args[used].type != FVM_VALUE_UNDEFINED)
    {
        double number = 0;
        FVM_Result result = fvm_avm1_number(c, args + used, &number);
        if (result != FVM_OK)
        {
            return result;
        }
        fvm_value_number(numbers + used, number);
        ++used;
    }
    return FVM_OK;
}


/* Project loaded constructor operands; unloaded construction keeps the host contract. */
FVM_Result loaded_constructor(
    FVM_Context *c, FVM_Object *, unsigned int count, const FVM_Value *args, FVM_Value *out, void *userdata)
{
    if (!c->swf_loaded)
    {
        return constructor(c, count, args, out, userdata, 0);
    }
    FVM_Object *receiver = 0;
    FVM_Result result = fvm_function_allocate_instance(c, (FVM_Object *)userdata, DATE_OBJECT, &receiver);
    if (result != FVM_OK)
    {
        return result;
    }


    /* [GC:] Argument callbacks cannot replace or reclaim the selected Date receiver. */
    FVM_ObjectRootScope receiver_root(c, receiver);
    FVM_Value numbers[FVM_DATE_ARGUMENT_LIMIT];
    unsigned int used = 0;
    result = project_arguments(c, count, args, numbers, used);
    return result == FVM_OK ? constructor(c, used, numbers, out, userdata, receiver) : result;
}


/* Date.UTC uses the same operand prefix; fewer than two projected values return undefined. */
FVM_Result
loaded_utc(FVM_Context *c, FVM_Object *self, unsigned int count, const FVM_Value *args, FVM_Value *out, void *userdata)
{
    if (!c->swf_loaded)
    {
        return utc(c, self, count, args, out, userdata);
    }
    FVM_Value numbers[FVM_DATE_ARGUMENT_LIMIT];
    unsigned int used = 0;
    FVM_Result result = project_arguments(c, count, args, numbers, used);
    if (result != FVM_OK)
    {
        return result;
    }
    if (used < 2)
    {
        fvm_value_undefined(out);
        return FVM_OK;
    }
    return utc(c, self, used, numbers, out, userdata);
}


/* [GC:] Numeric argument projections contain no object/string edges. The native
 * invocation retains the original operands while conversions run in source order. */
FVM_Result loaded_method(FVM_Context *c,
                         FVM_Object *self,
                         unsigned int count,
                         const FVM_Value *args,
                         FVM_Value *out,
                         void *userdata,
                         FVM_NativeFunction callback)
{
    if (!c->swf_loaded)
    {
        return callback(c, self, count, args, out, userdata);
    }
    if (!self || self->owner != c)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value numbers[FVM_DATE_ARGUMENT_LIMIT];
    unsigned int used = 0;
    FVM_Result result = project_arguments(c, count, args, numbers, used);
    if (result != FVM_OK)
    {
        return result;
    }
    if (self->resource_kind != DATE_OBJECT)
    {
        fvm_value_undefined(out);
        return FVM_OK;
    }
    return callback(c, self, used, numbers, out, userdata);
}

/* Preserve one stable native callback identity per Date method implementation. */
#define DATE_LOADED_WRAPPER(name)                                                                                      \
    FVM_Result loaded_##name(                                                                                          \
        FVM_Context *c, FVM_Object *self, unsigned int count, const FVM_Value *args, FVM_Value *out, void *userdata)   \
    {                                                                                                                  \
        return loaded_method(c, self, count, args, out, userdata, name);                                               \
    }
/* Dispatch value through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(value)
/* Dispatch text through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(text)
/* Dispatch get_year through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(get_year)
/* Dispatch get_month through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(get_month)
/* Dispatch get_date through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(get_date)
/* Dispatch get_hours through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(get_hours)
/* Dispatch get_minutes through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(get_minutes)
/* Dispatch get_seconds through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(get_seconds)
/* Dispatch get_milliseconds through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(get_milliseconds)
/* Dispatch get_day through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(get_day)
/* Dispatch get_old_year through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(get_old_year)
/* Dispatch get_offset through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(get_offset)
/* Dispatch get_utc_year through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(get_utc_year)
/* Dispatch get_utc_month through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(get_utc_month)
/* Dispatch get_utc_date through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(get_utc_date)
/* Dispatch get_utc_hours through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(get_utc_hours)
/* Dispatch get_utc_minutes through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(get_utc_minutes)
/* Dispatch get_utc_seconds through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(get_utc_seconds)
/* Dispatch get_utc_ms through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(get_utc_ms)
/* Dispatch get_utc_day through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(get_utc_day)
/* Dispatch get_utc_old_year through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(get_utc_old_year)
/* Dispatch set_time through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(set_time)
/* Dispatch set_year through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(set_year)
/* Dispatch set_month through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(set_month)
/* Dispatch set_date through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(set_date)
/* Dispatch set_hours through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(set_hours)
/* Dispatch set_minutes through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(set_minutes)
/* Dispatch set_seconds through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(set_seconds)
/* Dispatch set_milliseconds through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(set_milliseconds)
/* Dispatch set_old_year through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(set_old_year)
/* Dispatch set_utc_year through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(set_utc_year)
/* Dispatch set_utc_month through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(set_utc_month)
/* Dispatch set_utc_date through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(set_utc_date)
/* Dispatch set_utc_hours through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(set_utc_hours)
/* Dispatch set_utc_minutes through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(set_utc_minutes)
/* Dispatch set_utc_seconds through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(set_utc_seconds)
/* Dispatch set_utc_ms through the versioned Date argument projection. */
DATE_LOADED_WRAPPER(set_utc_ms)
#undef DATE_LOADED_WRAPPER
const Method methods[] = {{"getTime", loaded_value},
                          {"valueOf", loaded_value},
                          {"toString", loaded_text},
                          {"getFullYear", loaded_get_year},
                          {"getMonth", loaded_get_month},
                          {"getDate", loaded_get_date},
                          {"getHours", loaded_get_hours},
                          {"getMinutes", loaded_get_minutes},
                          {"getSeconds", loaded_get_seconds},
                          {"getMilliseconds", loaded_get_milliseconds},
                          {"getDay", loaded_get_day},
                          {"getYear", loaded_get_old_year},
                          {"getTimezoneOffset", loaded_get_offset},
                          {"getUTCFullYear", loaded_get_utc_year},
                          {"getUTCMonth", loaded_get_utc_month},
                          {"getUTCDate", loaded_get_utc_date},
                          {"getUTCHours", loaded_get_utc_hours},
                          {"getUTCMinutes", loaded_get_utc_minutes},
                          {"getUTCSeconds", loaded_get_utc_seconds},
                          {"getUTCMilliseconds", loaded_get_utc_ms},
                          {"getUTCDay", loaded_get_utc_day},
                          {"getUTCYear", loaded_get_utc_old_year},
                          {"setTime", loaded_set_time},
                          {"setFullYear", loaded_set_year},
                          {"setMonth", loaded_set_month},
                          {"setDate", loaded_set_date},
                          {"setHours", loaded_set_hours},
                          {"setMinutes", loaded_set_minutes},
                          {"setSeconds", loaded_set_seconds},
                          {"setMilliseconds", loaded_set_milliseconds},
                          {"setYear", loaded_set_old_year},
                          {"setUTCFullYear", loaded_set_utc_year},
                          {"setUTCMonth", loaded_set_utc_month},
                          {"setUTCDate", loaded_set_utc_date},
                          {"setUTCHours", loaded_set_utc_hours},
                          {"setUTCMinutes", loaded_set_utc_minutes},
                          {"setUTCSeconds", loaded_set_utc_seconds},
                          {"setUTCMilliseconds", loaded_set_utc_ms}};
