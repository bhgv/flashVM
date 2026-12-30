/* FlashVM: Built-in ActionScript objects: numeric.
 * File: src/standard/numeric.cpp.
 */

#include "../core/string_internal.hpp"
#include "primitive_state.hpp"
#include "math_constants.h"
#include "constructor_identity.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/property_lookup.hpp"
#include "movieclip_state.hpp"
#include "geometry_state.hpp"
#include "function_state.hpp"
#include "date_state.hpp"
#include "base_state.hpp"
#include "xml/xml_internal.hpp"
#include "data/data_internal.hpp"
#include "shared/shared_object.hpp"
#include "connection/connections.hpp"
#include "linked_sound.hpp"
#include "movieclip_button.hpp"
#include "video_class.hpp"
#include "camera.hpp"
#include "microphone.hpp"
#include "connection/net_stream.hpp"
#include "movie_loader.hpp"
#include "string_state.hpp"
#include "global_parsing.hpp"
#include "url_encoding.hpp"
#include "url_constants.h"
#include "time_constants.h"
#include "timers.hpp"
#include "timer_constants.h"
#include "stage_update.hpp"
#include "stage_avm1.hpp"
#include "stage_update_constants.h"
#include "flashvm/execution.h"
#include "flashvm/function.h"
#include "number_state.hpp"
#include "../avm1/coercion.hpp"
#include "error_state.hpp"
#include "../core/runtime.hpp"
#include "../core/random.hpp"
#include "flashvm/standard.h"
#include "flashvm/property.h"
#include "limbo_values.hpp"
#include "table_methods.hpp"
#include "regex_as.hpp"
#include <cmath>
#include <limits>
#include <cstring>

namespace
{ /* Define anonymous enum and its representation. */


enum
{
    BOOLEAN_OBJECT = FVM_RESOURCE_BOOLEAN,
    BOOLEAN_CLASS = FVM_RESOURCE_BOOLEAN_CLASS,
    GENERIC_PRIMITIVE_PROTOTYPE = FVM_RESOURCE_OBJECT /* Existing ordinary Object graph kind. */
};


/* Construct a quiet not-a-number value using the portable numeric helper. */
double nan_value()
{
    return std::numeric_limits<double>::quiet_NaN();
}


/* Construct signed infinity using the portable numeric helper. */
double infinity()
{
    return std::numeric_limits<double>::infinity();
}


/* Stable graph callback identifiers following the existing numeric function range. */
enum
{
    GLOBAL_NAN_GET = 158,      /* Versioned NaN getter. */
    GLOBAL_INFINITY_GET = 159, /* Versioned Infinity getter. */
    GLOBAL_CONSTANT_SET = 160  /* Mutable host state before a SWF is loaded. */
};


/* [GC:] Read the captured host value or the constant selected by the current SWF version. */
FVM_Result global_constant_get(FVM_Context *c, bool is_nan, FVM_Value *out, void *data)
{
    FVM_Object *state = (FVM_Object *)data;
    if (!state || state->owner != c)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!c->swf_loaded)
    {
        return fvm_object_get(c, state, "value", out);
    }
    fvm_value_undefined(out);
    if (c->swf_info.version > FVM_SWF_VERSION_4)
    {
        fvm_value_number(out, is_nan ? nan_value() : infinity());
    }
    return FVM_OK;
}


/* Read NaN through the current loaded version, without evaluating the receiver. */
FVM_Result global_nan_get(FVM_Context *c, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *out, void *data)
{
    return global_constant_get(c, true, out, data);
}


/* Read Infinity through the current loaded version, without evaluating the receiver. */
FVM_Result
global_infinity_get(FVM_Context *c, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *out, void *data)
{
    return global_constant_get(c, false, out, data);
}


/* [GC:] Preserve mutable unloaded host values in captured state; loaded constants ignore writes. */
FVM_Result
global_constant_set(FVM_Context *c, FVM_Object *, unsigned int n, const FVM_Value *a, FVM_Value *out, void *data)
{
    FVM_Object *state = (FVM_Object *)data;
    if (n != 1 || !state || state->owner != c)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_value_undefined(out);
    return c->swf_loaded ? FVM_OK : fvm_object_set(c, state, "value", a);
}


/* Recognize the whitespace accepted by numeric string conversion. */
bool whitespace(unsigned char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\v' || c == '\f';
}


/* Decode an ASCII hexadecimal digit, or report an invalid character. */
int hex_digit(unsigned char c)
{
    if (c >= '0' && c <= '9')
    {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f')
    {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F')
    {
        return c - 'A' + 10;
    }
    return -1;
}

/* This bounded parser accepts decimal/hexadecimal primitive numeric strings.
 * It deliberately does not delegate syntax or decimal separators to locale. */


/* Parse number. */
double parse_number(const char *text)
{
    const unsigned char *p = (const unsigned char *)text;
    while (whitespace(*p))
    {
        ++p;
    }
    if (!*p)
    {
        return 0;
    }
    bool negative = false, sign = false;
    if (*p == '+' || *p == '-')
    {
        sign = true;
        negative = *p == '-';
        ++p;
    }
    if (std::strncmp((const char *)p, "Infinity", 8) == 0)
    {
        p += 8;
        while (whitespace(*p))
        {
            ++p;
        }
        return *p ? nan_value() : (negative ? -infinity() : infinity());
    }
    if (!sign && p[0] == '0' && (p[1] == 'x' || p[1] == 'X'))
    {
        p += 2;
        double value = 0;
        unsigned int digits = 0;
        while (hex_digit(*p) >= 0)
        {
            value = value * 16 + hex_digit(*p++);
            ++digits;
        }
        while (whitespace(*p))
        {
            ++p;
        }
        return !digits || *p ? nan_value() : value;
    }

    /* Initialization / Инициализация локального состояния. */
    double value = 0;
    unsigned int significant = 0;
    long fraction = 0, dropped = 0;
    bool digits = false, dot = false;
    while ((*p >= '0' && *p <= '9') || (!dot && *p == '.'))
    {
        if (*p == '.')
        {
            dot = true;
            ++p;
            continue;
        }
        digits = true;
        if (dot && fraction < 100000)
        {
            ++fraction;
        }
        unsigned int digit = *p++ - '0';
        if (!significant && digit == 0)
        {
            continue;
        }
        if (significant < 19)
        {
            value = value * 10 + digit;
            ++significant;
        }
        else if (dropped < 100000)
        {
            ++dropped;
        }
    }
    if (!digits)
    {
        return nan_value();
    }
    long exponent = 0;
    if (*p == 'e' || *p == 'E')
    {
        ++p;
        bool minus = false;
        if (*p == '+' || *p == '-')
        {
            minus = *p == '-';
            ++p;
        }
        if (*p < '0' || *p > '9')
        {
            return nan_value();
        }
        while (*p >= '0' && *p <= '9')
        {
            if (exponent < 100000)
            {
                exponent = exponent * 10 + (*p - '0');
            }
            if (exponent > 100000)
            {
                exponent = 100000;
            }
            ++p;
        }
        if (minus)
        {
            exponent = -exponent;
        }
    }
    while (whitespace(*p))
    {
        ++p;
    }
    if (*p)
    {
        return nan_value();
    }
    exponent += dropped - fraction;
    if (value != 0)
    {
        if (exponent > 1000)
        {
            value = infinity();
        }
        else if (exponent < -1000)
        {
            value = 0;
        }
        else
        { /* Split scaling so pow itself cannot underflow before multiplication. */
            while (exponent > 300)
            {
                value *= 1e300;
                exponent -= 300;
            }
            while (exponent < -300)
            {
                value *= 1e-300;
                exponent += 300;
            }
            value *= std::pow(10.0, (double)exponent);
        }
    }
    return negative ? -value : value;
}


/* Detect a zero with the IEEE negative sign bit. */
bool negative_zero(double value)
{
    return value == 0 && 1.0 / value < 0;
}


/* Read a Math numeric argument; missing loaded arguments use versioned undefined. */
FVM_Result math_argument(FVM_Context *c, unsigned int count, const FVM_Value *args, unsigned int index, double *out)
{
    if (index >= count)
    {
        if (c->swf_loaded)
        {
            FVM_Value missing;
            fvm_value_undefined(&missing);
            return fvm_avm1_number(c, &missing, out);
        }
        *out = nan_value();
        return FVM_OK;
    }
    return fvm_avm1_number(c, &args[index], out);
}


/* Read a global predicate argument with AVM1 coercion; missing operands stay NaN. */
FVM_Result argument(FVM_Context *c, unsigned int count, const FVM_Value *args, unsigned int index, double *out)
{
    if (index >= count)
    {
        *out = nan_value();
        return FVM_OK;
    }
    return fvm_avm1_number(c, &args[index], out);
}


/* Define Operation enum and its representation. */
enum Operation
{
    ABS,
    ACOS,
    ASIN,
    ATAN,
    ATAN2,
    CEIL,
    COS,
    EXP,
    FLOOR,
    LOG,
    MAX,
    MIN,
    POW,
    RANDOM,
    ROUND,
    SIN,
    SQRT,
    TAN,
    UNKNOWN_MATH_METHOD
};


/* Coerce arguments and execute the selected built-in Math operation. */
FVM_Result math_operation(FVM_Context *c, unsigned int count, const FVM_Value *args, FVM_Value *out, Operation op)
{
    double x = 0, y = 0, result = 0;
    FVM_Result status = FVM_OK;
    if (c->swf_loaded)
    { /* Flash evaluates the first two operands even for unary/random methods. */
        status = math_argument(c, count, args, 0, &x);
        if (status == FVM_OK)
        {
            status = math_argument(c, count, args, 1, &y);
        }
        if (status != FVM_OK)
        {
            return status;
        }
        if (c->swf_info.version <= FVM_SWF_VERSION_6 && op != RANDOM && !((op == MIN || op == MAX) && !count) &&
            !(op == POW && count == 1 && x == 1) &&
            (!count || ((op == MIN || op == MAX || op == POW || op == ATAN2) && count < 2)))
        {
            fvm_value_number(out, nan_value());
            return FVM_OK;
        }
    }
    if (op == RANDOM)
    { /* Context-local 32-bit LCG; no shared libc rand state between workers. */
        fvm_value_number(out, (double)fvm_random_next(c) / FVM_UINT32_MODULUS);
        return FVM_OK;
    }
    if (!c->swf_loaded)
    {
        status = math_argument(c, count, args, 0, &x);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    if ((op == MAX || op == MIN) && c->swf_loaded)
    {
        if (!count)
        {
            result = op == MAX ? -infinity() : infinity();
        }
        else if (x != x || y != y)
        {
            result = nan_value();
        }
        else if (op == MAX)
        {
            result = x > y || (x == 0 && y == 0 && !negative_zero(x)) ? x : y;
        }
        else
        {
            result = x < y || (x == 0 && y == 0 && negative_zero(x)) ? x : y;
        }
    }
    else if (op == MAX || op == MIN)
    {
        result = op == MAX ? -infinity() : infinity();
        for (unsigned int i = 0; i < count; ++i)
        {
            status = math_argument(c, count, args, i, &x);
            if (status != FVM_OK)
            {
                return status;
            }
            if (x != x)
            {
                result = x;
                break;
            }
            if ((op == MAX && x > result) || (op == MIN && x < result) ||
                (x == 0 && result == 0 && (op == MAX ? !negative_zero(x) : negative_zero(x))))
            {
                result = x;
            }
        }
    }
    else if (op == POW || op == ATAN2)
    {
        if (!c->swf_loaded)
        {
            status = math_argument(c, count, args, 1, &y);
        }
        if (status != FVM_OK)
        {
            return status;
        }
        if (op == ATAN2)
        {
            result = std::atan2(x, y);
        }
        else if (y == 0)
        {
            result = 1;
        }
        else if (std::fabs(x) == 1 && std::fabs(y) == infinity())
        {
            result = nan_value();
        }
        else
        {
            result = std::pow(x, y);
        }
    }
    else
    {
        switch (op)
        {
        case UNKNOWN_MATH_METHOD:
            result = nan_value();
            break;
        case ABS:
            result = std::fabs(x);
            break;
        case ACOS:
            result = std::acos(x);
            break;
        case ASIN:
            result = std::asin(x);
            break;
        case ATAN:
            result = std::atan(x);
            break;
        case CEIL:
            result = std::ceil(x);
            break;
        case COS:
            result = std::cos(x);
            break;
        case EXP:
            result = std::exp(x);
            break;
        case FLOOR:
            result = std::floor(x);
            break;
        case LOG:
            result = std::log(x);
            break;
        case ROUND:
            if (x != x || std::fabs(x) >= 4503599627370496.0 || x == 0)
            {
                result = x;
            }
            else if (x < 0 && x >= -0.5)
            {
                result = -0.0;
            }
            else
            {
                result = std::floor(x) + ((x - std::floor(x)) >= 0.5 ? 1.0 : 0.0);
            }
            break;
        case SIN:
            result = std::sin(x);
            break;
        case SQRT:
            result = std::sqrt(x);
            break;
        case TAN:
            result = std::tan(x);
            break;
        default:
            return FVM_ERROR;
        }
    }
    fvm_value_number(out, result);
    return FVM_OK;
}

#define MATH_WRAPPER(name, operation)                                                                                  \
    FVM_Result name(FVM_Context *c, FVM_Object *, unsigned int n, const FVM_Value *a, FVM_Value *o, void *)            \
    {                                                                                                                  \
        return math_operation(c, n, a, o, operation);                                                                  \
    }
/* Dispatch this Math operation through the shared numeric implementation. */
MATH_WRAPPER(math_abs, ABS)
/* Dispatch this Math operation through the shared numeric implementation. */
MATH_WRAPPER(math_acos, ACOS)
/* Dispatch this Math operation through the shared numeric implementation. */
MATH_WRAPPER(math_asin, ASIN)
/* Dispatch this Math operation through the shared numeric implementation. */
MATH_WRAPPER(math_atan, ATAN)
/* Dispatch this Math operation through the shared numeric implementation. */
MATH_WRAPPER(math_atan2, ATAN2)
/* Dispatch this Math operation through the shared numeric implementation. */
MATH_WRAPPER(math_ceil, CEIL)
/* Dispatch this Math operation through the shared numeric implementation. */
MATH_WRAPPER(math_cos, COS)
/* Dispatch this Math operation through the shared numeric implementation. */
MATH_WRAPPER(math_exp, EXP)
/* Dispatch this Math operation through the shared numeric implementation. */
MATH_WRAPPER(math_floor, FLOOR)
/* Dispatch this Math operation through the shared numeric implementation. */
MATH_WRAPPER(math_log, LOG)
/* Dispatch this Math operation through the shared numeric implementation. */
MATH_WRAPPER(math_max, MAX)
/* Dispatch this Math operation through the shared numeric implementation. */
MATH_WRAPPER(math_min, MIN)
/* Dispatch this Math operation through the shared numeric implementation. */
MATH_WRAPPER(math_pow, POW)
/* Dispatch this Math operation through the shared numeric implementation. */
MATH_WRAPPER(math_random, RANDOM)
/* Dispatch this Math operation through the shared numeric implementation. */
MATH_WRAPPER(math_round, ROUND)
/* Dispatch this Math operation through the shared numeric implementation. */
MATH_WRAPPER(math_sin, SIN)
/* Dispatch this Math operation through the shared numeric implementation. */
MATH_WRAPPER(math_sqrt, SQRT)
/* Dispatch this Math operation through the shared numeric implementation. */
MATH_WRAPPER(math_tan, TAN)
MATH_WRAPPER(math_unknown, UNKNOWN_MATH_METHOD)


/* EN: Resolve AVM1 Math IDs independently of graph IDs and writable script properties.
 * RU: Разрешать индексы Math AVM1 независимо от ID графа и изменяемых свойств скрипта. */
FVM_Result math_asnative(FVM_Context *c, FVM_Object *, unsigned int count, const FVM_Value *args, FVM_Value *out, void *)
{
    static const FVM_NativeFunction operations[] = {
        math_abs, math_min, math_max, math_sin, math_cos, math_atan2, math_tan, math_exp, math_log,
        math_sqrt, math_round, math_random, math_floor, math_ceil, math_atan, math_asin, math_acos, math_pow
    };
    fvm_value_undefined(out);
    if (!c->swf_loaded || count != 2)
    {
        return FVM_OK;
    }
    FVM_Value category, index;
    FVM_Result status = fvm_exec_to_number(c, 1, args, &category);
    if (status == FVM_OK)
    {
        status = fvm_exec_to_number(c, 1, args + 1, &index);
    }
    if (status != FVM_OK || category.number != FVM_MATH_ASNATIVE_CATEGORY)
    {
        return status;
    }
    const size_t size = sizeof(operations) / sizeof(operations[0]);
    const FVM_NativeFunction callback = index.number >= 0 && index.number < size
                                           ? operations[(size_t)index.number]
                                           : math_unknown;
    FVM_Object *function = 0;
    status = fvm_function_create_native(c, callback, 0, 0, &function);
    if (status == FVM_OK)
    {
        out->type = FVM_VALUE_OBJECT;
        out->object = function;
    }
    return status;
}
#undef MATH_WRAPPER


/* Define Method struct and its representation. */
struct Method
{
    const char *name;
    FVM_NativeFunction callback;
};

const Method math_methods[] = {{"abs", math_abs},
                               {"acos", math_acos},
                               {"asin", math_asin},
                               {"atan", math_atan},
                               {"atan2", math_atan2},
                               {"ceil", math_ceil},
                               {"cos", math_cos},
                               {"exp", math_exp},
                               {"floor", math_floor},
                               {"log", math_log},
                               {"max", math_max},
                               {"min", math_min},
                               {"pow", math_pow},
                               {"random", math_random},
                               {"round", math_round},
                               {"sin", math_sin},
                               {"sqrt", math_sqrt},
                               {"tan", math_tan}};

/* Native Math constant names shared by installation and first-load activation. */
const char *const math_constant_names[FVM_MATH_CONSTANT_COUNT] = {
    "E", "LN10", "LN2", "LOG10E", "LOG2E", "PI", "SQRT1_2", "SQRT2"};


/* Compute the existing host-derived values without changing numeric compatibility policy. */
void math_constant_values(double *out)
{
    const double values[FVM_MATH_CONSTANT_COUNT] = {std::exp(1.0),
                                                    std::log(10.0),
                                                    std::log(2.0),
                                                    1 / std::log(10.0),
                                                    1 / std::log(2.0),
                                                    std::acos(-1.0),
                                                    std::sqrt(0.5),
                                                    std::sqrt(2.0)};
    for (size_t i = 0; i < FVM_MATH_CONSTANT_COUNT; ++i)
    {
        out[i] = values[i];
    }
}


/* Select fixed loaded constants while keeping the historical host-only values. */
void math_loaded_constant_values(double *out)
{
    const double values[FVM_MATH_CONSTANT_COUNT] = {FVM_MATH_CONSTANT_E,
                                                    FVM_MATH_CONSTANT_LN10,
                                                    FVM_MATH_CONSTANT_LN2,
                                                    FVM_MATH_CONSTANT_LOG10E,
                                                    FVM_MATH_CONSTANT_LOG2E,
                                                    FVM_MATH_CONSTANT_PI,
                                                    FVM_MATH_CONSTANT_SQRT1_2,
                                                    FVM_MATH_CONSTANT_SQRT2};
    for (size_t i = 0; i < FVM_MATH_CONSTANT_COUNT; ++i)
    {
        out[i] = values[i];
    }
}


/* Transactional namespace state prepared before any loaded layout is committed. */
struct MathActivation
{
    FVM_MethodAttributeActivation attributes;                  /* Namespace and prepared flags. */
    fvm_detail::map<fvm_detail::string, FVM_Value> properties; /* Copied data slots. */
};


/* Prepare first-load defaults only; replaced globals/slots and custom metadata stay intact. */
void math_prepare_loaded(FVM_Context *c, MathActivation &state)
{
    if (c->swf_loaded || c->global->accessors.find("Math") != c->global->accessors.end())
    {
        return;
    }
    fvm_detail::map<fvm_detail::string, FVM_Value>::iterator global = c->global->properties.find("Math");
    if (global == c->global->properties.end() || global->second.type != FVM_VALUE_OBJECT ||
        global->second.object->resource_kind != FVM_RESOURCE_MATH_NAMESPACE)
    {
        return;
    }
    FVM_Object *math = global->second.object;
    FVM_MethodAttributeActivation &out = state.attributes;
    out.attributes = math->attributes;
    state.properties = math->properties;
    for (size_t i = 0; i < sizeof(math_methods) / sizeof(math_methods[0]); ++i)
    {
        fvm_stage_default_method_flags(
            math, math_methods[i].name, math_methods[i].callback, FVM_MATH_LOADED_PROPERTY_FLAGS, out.attributes);
    }
    double values[FVM_MATH_CONSTANT_COUNT];
    math_constant_values(values);
    double loaded_values[FVM_MATH_CONSTANT_COUNT];
    math_loaded_constant_values(loaded_values);
    for (size_t i = 0; i < FVM_MATH_CONSTANT_COUNT; ++i)
    {
        const char *name = math_constant_names[i];
        fvm_detail::map<fvm_detail::string, FVM_Value>::iterator value = math->properties.find(name);
        fvm_detail::map<fvm_detail::string, unsigned int>::iterator flags = out.attributes.find(name);
        if (value != math->properties.end() && value->second.type == FVM_VALUE_NUMBER &&
            value->second.number == values[i] && !value->second.metatable &&
            (flags == out.attributes.end() || !flags->second) && math->accessors.find(name) == math->accessors.end() &&
            math->methods.find(name) == math->methods.end())
        {
            out.attributes[name] = FVM_MATH_LOADED_PROPERTY_FLAGS;
            fvm_value_number(&state.properties[name], loaded_values[i]);
        }
    }
    /* [GC:] The live global retains this namespace until allocation-free commit. */
    out.prototype = math;
}


/* Convert Number() arguments with AVM1 rules, retaining unloaded host behavior. */
FVM_Result number_call(FVM_Context *c, FVM_Object *, unsigned int n, const FVM_Value *a, FVM_Value *o, void *)
{

    /* Initialization / Инициализация локального состояния. */
    double number = 0;
    FVM_Result result = n ? fvm_avm1_number(c, &a[0], &number) : FVM_OK;
    if (result == FVM_OK)
    {
        fvm_value_number(o, number);
    }
    return result;
}


/* Implement the Boolean() global conversion call. */
FVM_Result boolean_call(FVM_Context *c, FVM_Object *, unsigned int n, const FVM_Value *a, FVM_Value *o, void *)
{
    if (!n && c->swf_loaded)
    {
        fvm_value_undefined(o);
        return FVM_OK;
    }
    bool truth = false;
    FVM_Result result = n ? fvm_avm1_boolean(c, a[0], &truth) : FVM_OK;
    if (result == FVM_OK)
    {
        fvm_value_boolean(o, truth);
    }
    return result;
}


/* Unbox Boolean data; loaded non-Boolean receivers return undefined without coercion. */
FVM_Result boolean_value(FVM_Context *c, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    if (!self || self->owner != c)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (self->resource_kind != BOOLEAN_OBJECT)
    {
        fvm_value_undefined(out);
        return c->swf_loaded ? FVM_OK : FVM_INVALID_ARGUMENT;
    }
    if (!self->resource_result_valid || self->resource_result.type != FVM_VALUE_BOOLEAN)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = self->resource_result;
    return FVM_OK;
}


/* Format a Boolean receiver as the strings true or false. */
FVM_Result
boolean_string(FVM_Context *c, FVM_Object *self, unsigned int n, const FVM_Value *args, FVM_Value *out, void *)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Value value;
    FVM_Result result = boolean_value(c, self, n, args, &value, 0);
    if (result != FVM_OK)
    {
        return result;
    }
    if (value.type == FVM_VALUE_UNDEFINED)
    {
        *out = value;
        return FVM_OK;
    }
    return fvm_value_string(out, value.boolean ? "true" : "false");
}


/* Create a boxed Boolean instance with its native value state. */
FVM_Result
boolean_constructor(FVM_Context *c, FVM_Object *, unsigned int n, const FVM_Value *args, FVM_Value *out, void *userdata)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *klass = (FVM_Object *)userdata;
    FVM_Value prototype, value;
    FVM_Object *object = 0;
    FVM_Result result = FVM_OK;
    if (c->swf_loaded)
    {
        result = fvm_function_allocate_instance(c, klass, BOOLEAN_OBJECT, &object);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    else
    {
        result = fvm_object_get(c, klass, "prototype", &prototype);
        if (result != FVM_OK)
        {
            return result;
        }
        if (prototype.type != FVM_VALUE_OBJECT)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }


    /* [GC:] Retain the prepared receiver throughout versioned Boolean conversion. */
    FVM_ObjectRootScope object_root(c, object);
    /* A missing constructor argument stores false, unlike the global function. */
    bool truth = false;
    result = n ? fvm_avm1_boolean(c, args[0], &truth) : FVM_OK;
    if (result != FVM_OK)
    {
        return result;
    }
    fvm_value_boolean(&value, truth);
    if (!c->swf_loaded)
    {
        result = fvm_object_create(c, &object);
        if (result != FVM_OK)
        {
            return result;
        }
        object->resource_kind = BOOLEAN_OBJECT;
        object->prototype = prototype.object;
    }
    /* [GC:] The primitive and prototype are traced with the boxed receiver. */
    object->resource_result = value;
    object->resource_result_valid = true;
    fvm_value_undefined(out);

    /* Computation / Вычисление и обновление состояния. */
    out->type = FVM_VALUE_OBJECT;
    out->object = object;
    return FVM_OK;
}


/* Coerce the argument to Number and test whether it is NaN. */
FVM_Result isnan_call(FVM_Context *c, FVM_Object *, unsigned int n, const FVM_Value *a, FVM_Value *o, void *)
{

    /* Initialization / Инициализация локального состояния. */
    double number;
    FVM_Result result = argument(c, n, a, 0, &number);
    if (result == FVM_OK)
    {
        fvm_value_boolean(o, number != number);
    }
    return result;
}


/* Coerce the argument to Number and test whether it is finite. */
FVM_Result isfinite_call(FVM_Context *c, FVM_Object *, unsigned int n, const FVM_Value *a, FVM_Value *o, void *)
{

    /* Initialization / Инициализация локального состояния. */
    double number;
    FVM_Result result = argument(c, n, a, 0, &number);
    if (result == FVM_OK)
    {
        fvm_value_boolean(o, number == number && std::fabs(number) != infinity());
    }
    return result;
}


/* Read the existing context clock without converting or evaluating unused arguments. */
FVM_Result get_timer_call(FVM_Context *c, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_value_undefined(out);
    if (!c || c->destroying || c->gc_collecting || c->gc_releasing)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (c->swf_loaded && c->swf_info.version < FVM_TIME_MIN_SWF_VERSION)
    {
        return FVM_UNSUPPORTED;
    }
    return fvm_exec_get_time(c, out);
}

/* Keep the seven legacy entries in order; appended callbacks use explicit graph IDs. */
const Method global_functions[] = {{"Number", number_call},
                                   {"Boolean", boolean_call},
                                   {"isNaN", isnan_call},
                                   {"isFinite", isfinite_call},
                                   {"parseInt", fvm_builtin_parse_int},
                                   {"parseFloat", fvm_builtin_parse_float},
                                   {"String", fvm_builtin_string},
                                   {"escape", fvm_builtin_escape},
                                   {"unescape", fvm_builtin_unescape},
                                   {"getTimer", get_timer_call},
                                   {"setInterval", fvm_builtin_set_interval},
                                   {"clearInterval", fvm_builtin_clear_interval},
                                   {"setTimeout", fvm_builtin_set_timeout},
                                   {"clearTimeout", fvm_builtin_clear_timeout},
                                   {"updateAfterEvent", fvm_builtin_update_after_event},
                                   {"getURL", fvm_builtin_get_url}};
} // namespace


/* [GC:] Prepare all builtin layouts and copied attribute tables before String activation.
 * No allocation or callback follows its commit, so load failures preserve every prototype. */
FVM_Result fvm_primitive_activate_loaded(FVM_Context *c)
{
    /* Loaded contexts keep their live builtin state when another movie replaces
     * the SWF bytes. Host-layout activation belongs only to the first load. */
    if (!c->standard_library || c->swf_loaded)
    {
        return FVM_OK;
    }
    try
    {
        MathActivation math_attributes;
        math_prepare_loaded(c, math_attributes);
        FVM_MethodAttributeActivation string_class_attributes;
        fvm_string_prepare_class_loaded(c, string_class_attributes);
        FVM_MethodAttributeActivation function_attributes, error_attributes;
        fvm_function_prepare_loaded(c, function_attributes);
        fvm_error_prepare_loaded(c, error_attributes);
        FVM_BasePrototypeActivation base;
        fvm_base_prepare_loaded(c, base);
        FVM_NumberPrototypeActivation number;
        fvm_number_prepare_loaded(c, number);
        FVM_Object *boolean = 0;
        fvm_detail::map<fvm_detail::string, unsigned int> boolean_attributes;
        FVM_DatePrototypeActivation date;
        fvm_date_prepare_loaded(c, date);
        fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::iterator ctor = c->constructors.find("Boolean");
        if (ctor != c->constructors.end() && ctor->second.callback == boolean_constructor && ctor->second.root)
        {
            FVM_Object *klass = ctor->second.root;
            fvm_detail::map<fvm_detail::string, FVM_Value>::iterator stored = klass->properties.find("prototype");
            if (stored != klass->properties.end() && stored->second.type == FVM_VALUE_OBJECT && stored->second.object)
            {
                FVM_Object *proto = stored->second.object;
                if (proto->resource_kind == BOOLEAN_OBJECT && proto->resource_result_valid &&
                    proto->resource_result.type == FVM_VALUE_BOOLEAN && !proto->resource_result.boolean)
                {
                    fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::iterator value =
                        proto->methods.find("valueOf");
                    fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::iterator text =
                        proto->methods.find("toString");
                    if (value != proto->methods.end() && value->second.callback == boolean_value &&
                        text != proto->methods.end() && text->second.callback == boolean_string)
                    {
                        boolean = proto;
                    }
                }
            }
        }
        if (boolean)
        {
            boolean_attributes = boolean->attributes;
            const char *names[] = {"valueOf", "toString"};
            for (unsigned int i = 0; i < 2; ++i)
            {
                fvm_detail::map<fvm_detail::string, unsigned int>::iterator flags = boolean_attributes.find(names[i]);
                if (flags != boolean_attributes.end() && flags->second == 1 &&
                    boolean->properties.find(names[i]) == boolean->properties.end() &&
                    boolean->accessors.find(names[i]) == boolean->accessors.end())
                {
                    flags->second = 3;
                }
            }
        }
        FVM_Result result = fvm_string_activate_loaded(c);
        if (result != FVM_OK)
        {
            return result;
        }
        /* [GC:] Only numeric slots change; the live namespace retains every other edge.
         * Both swaps allocate nothing after the final fallible activation. */
        if (math_attributes.attributes.prototype)
        {
            math_attributes.attributes.prototype->properties.swap(math_attributes.properties);
        }
        fvm_commit_method_attributes(math_attributes.attributes);
        fvm_commit_method_attributes(string_class_attributes);
        fvm_commit_method_attributes(function_attributes);
        fvm_commit_method_attributes(error_attributes);
        fvm_base_commit_loaded(base);
        fvm_date_commit_loaded(date);
        fvm_number_commit_loaded(number);
        if (boolean)
        {
            boolean->resource_kind = GENERIC_PRIMITIVE_PROTOTYPE;
            boolean->resource_result_valid = false;
            fvm_value_undefined(&boolean->resource_result);
            boolean->attributes.swap(boolean_attributes);
        }
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* Map a native numeric callback to its stable serialization identifier. */
unsigned long fvm_numeric_callback_id(FVM_NativeFunction callback)
{
    if (callback == math_asnative)
    {
        return FVM_MATH_ASNATIVE_CALLBACK;
    }
    if (callback == math_unknown)
    {
        return FVM_MATH_UNKNOWN_CALLBACK;
    }
    unsigned long limbo = fvm_limbo_callback_id(callback);
    if (limbo)
    {
        return limbo;
    }
    const unsigned long table = fvm_table_callback_id(callback);
    if (table)
    {
        return table;
    }
    if (callback == fvm_builtin_update_after_event)
    {
        return FVM_STAGE_UPDATE_CALLBACK;
    }
    if (callback == fvm_builtin_set_interval)
    {
        return FVM_TIMERS_SET_INTERVAL_CALLBACK;
    }
    if (callback == fvm_builtin_clear_interval)
    {
        return FVM_TIMERS_CLEAR_INTERVAL_CALLBACK;
    }
    if (callback == fvm_builtin_set_timeout)
    {
        return FVM_TIMERS_SET_TIMEOUT_CALLBACK;
    }
    if (callback == fvm_builtin_clear_timeout)
    {
        return FVM_TIMERS_CLEAR_TIMEOUT_CALLBACK;
    }
    if (callback == get_timer_call)
    {
        return FVM_TIME_GET_TIMER_CALLBACK;
    }
    if (callback == fvm_builtin_escape)
    {
        return FVM_URL_ESCAPE_CALLBACK;
    }
    if (callback == fvm_builtin_unescape)
    {
        return FVM_URL_UNESCAPE_CALLBACK;
    }
    if (callback == fvm_builtin_get_url)
    {
        return FVM_URL_GET_CALLBACK;
    }
    if (callback == global_nan_get)
    {
        return GLOBAL_NAN_GET;
    }
    if (callback == global_infinity_get)
    {
        return GLOBAL_INFINITY_GET;
    }
    if (callback == global_constant_set)
    {
        return GLOBAL_CONSTANT_SET;
    }
    if (callback == boolean_value)
    {
        return 1;
    }
    if (callback == boolean_string)
    {
        return 2;
    }
    for (size_t i = 0; i < sizeof(math_methods) / sizeof(math_methods[0]); ++i)
    {
        if (callback == math_methods[i].callback)
        {
            return 100 + (unsigned long)i;
        }
    }
    if (callback == boolean_constructor)
    {
        return 3;
    }
    for (size_t i = 0; i < FVM_NUMERIC_LEGACY_GLOBAL_COUNT; ++i)
    {
        if (callback == global_functions[i].callback)
        {
            return FVM_NUMERIC_GLOBAL_CALLBACK_BASE + (unsigned long)i;
        }
    }
    return 0;
}


/* Restore a native numeric callback from its stable serialization identifier. */
FVM_NativeFunction fvm_numeric_callback_from_id(unsigned long id)
{
    if (id == FVM_MATH_ASNATIVE_CALLBACK)
    {
        return math_asnative;
    }
    if (id == FVM_MATH_UNKNOWN_CALLBACK)
    {
        return math_unknown;
    }
    FVM_NativeFunction limbo = fvm_limbo_callback(id);
    if (limbo)
    {
        return limbo;
    }
    FVM_NativeFunction table = fvm_table_callback(id);
    if (table)
    {
        return table;
    }
    if (id == FVM_STAGE_UPDATE_CALLBACK)
    {
        return fvm_builtin_update_after_event;
    }
    if (id == FVM_TIMERS_SET_INTERVAL_CALLBACK)
    {
        return fvm_builtin_set_interval;
    }
    if (id == FVM_TIMERS_CLEAR_INTERVAL_CALLBACK)
    {
        return fvm_builtin_clear_interval;
    }
    if (id == FVM_TIMERS_SET_TIMEOUT_CALLBACK)
    {
        return fvm_builtin_set_timeout;
    }
    if (id == FVM_TIMERS_CLEAR_TIMEOUT_CALLBACK)
    {
        return fvm_builtin_clear_timeout;
    }
    if (id == FVM_TIME_GET_TIMER_CALLBACK)
    {
        return get_timer_call;
    }
    if (id == FVM_URL_ESCAPE_CALLBACK)
    {
        return fvm_builtin_escape;
    }
    if (id == FVM_URL_UNESCAPE_CALLBACK)
    {
        return fvm_builtin_unescape;
    }
    if (id == FVM_URL_GET_CALLBACK)
    {
        return fvm_builtin_get_url;
    }
    if (id == GLOBAL_NAN_GET)
    {
        return global_nan_get;
    }
    if (id == GLOBAL_INFINITY_GET)
    {
        return global_infinity_get;
    }
    if (id == GLOBAL_CONSTANT_SET)
    {
        return global_constant_set;
    }
    if (id == 3)
    {
        return boolean_constructor;
    }
    if (id >= FVM_NUMERIC_GLOBAL_CALLBACK_BASE &&
        id < FVM_NUMERIC_GLOBAL_CALLBACK_BASE + FVM_NUMERIC_LEGACY_GLOBAL_COUNT)
    {
        return global_functions[id - FVM_NUMERIC_GLOBAL_CALLBACK_BASE].callback;
    }
    if (id == 1)
    {
        return boolean_value;
    }
    if (id == 2)
    {
        return boolean_string;
    }
    if (id >= 100 && id < 100 + sizeof(math_methods) / sizeof(math_methods[0]))
    {
        return math_methods[id - 100].callback;
    }
    return 0;
}


/* Coerce an ActionScript value to Number using its primitive representation. */
extern "C" FVM_Result fvm_value_to_number(FVM_Context *c, const FVM_Value *value, double *out)
{
    if (!c || !value || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (fvm_validate_value(c, value) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    switch (value->type)
    {
    case FVM_VALUE_UNDEFINED:
        *out = nan_value();
        return FVM_OK;
    case FVM_VALUE_NULL:
        *out = 0;
        return FVM_OK;
    case FVM_VALUE_BOOLEAN:
        *out = value->boolean ? 1 : 0;
        return FVM_OK;
    case FVM_VALUE_NUMBER:
        *out = value->number;
        return FVM_OK;
    case FVM_VALUE_STRING:
        if (!value->string)
        {
            return FVM_INVALID_ARGUMENT;
        }
        /* Number consumes the entire string; an embedded NUL is not a terminator. */
        {
            size_t n = fvm_string_size(*value);
            if (std::memchr(value->string, 0, n))
            {
                *out = nan_value();
            }
            else
            {
                try
                {


                    fvm_detail::string terminated(value->string, n);
                    *out = parse_number(terminated.c_str());
                }
                catch (const std::bad_alloc &)
                {
                    return FVM_OUT_OF_MEMORY;
                }
            }
        }
        return FVM_OK;
    case FVM_VALUE_OBJECT:
    {
        FVM_Value primitive;
        FVM_Result r = fvm_to_primitive(c, value, false, &primitive);
        return r == FVM_OK ? fvm_value_to_number(c, &primitive, out) : r;
    }
    default:
        return FVM_INVALID_ARGUMENT;
    }
}


/* Install the supported standard constructors and global numeric functions. */
extern "C" FVM_Result fvm_standard_install(FVM_Context *c)
{ /* [GC:] Учитываем флаг активной сборки и предотвращаем повторный вход. */
    if (!c || c->destroying || c->gc_collecting)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        const char *names[] = {"Math",
                               "Number",
                               "Boolean",
                               "isNaN",
                               "isFinite",
                               "NaN",
                               "Infinity",
                               "Error",
                               "ASnative",
                               "parseInt",
                               "parseFloat",
                               "escape",
                               "unescape",
                               "getTimer",
                               "setInterval",
                               "clearInterval",
                               "setTimeout",
                               "clearTimeout",
                               "updateAfterEvent",
                               "getURL",
                               "_limbo",
                               "Table",
                               "String",
                               "Object",
                               "Array",
                               "ASSetPropFlags",
                               "Date",
                               "Function",
                               "Sound",
                               "Stage",
                               "MovieClip",
                               "MovieClipLoader",
                               "XMLSocket",
                               "LocalConnection",
                               "Button",
                               "XML",
                               "XMLNode",
                               "LoadVars",
                               "SharedObject",
                               "flash",
                               "flash.geom.Point",
                               "flash.geom.Matrix",
                               "flash.geom.Rectangle",
                               "flash.geom.ColorTransform",
                               "flash.geom.Transform",
                               "flash.display.BitmapData"};
        if (c->standard_library)
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
        { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            FVM_Value math;
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            FVM_Result result = fvm_get_global(c, "Math", &math);
            /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
            if (result != FVM_OK || math.type != FVM_VALUE_OBJECT ||
                /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                math.object->resource_kind != FVM_RESOURCE_MATH_NAMESPACE)
            { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
                return FVM_INVALID_ARGUMENT;
            }
            /* [GC:] Обходим корни, ссылки или записи кучи в этой фазе сборки. */
            for (size_t i = 0; i < sizeof(math_methods) / sizeof(math_methods[0]); ++i)
            /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
            { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::iterator it =
                    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                    math.object->methods.find(math_methods[i].name);
                /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
                if (it == math.object->methods.end() ||
                    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                    it->second.callback != math_methods[i].callback)
                { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
                    return FVM_INVALID_ARGUMENT;
                }
                /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
            }
            /* [GC:] Обходим корни, ссылки или записи кучи в этой фазе сборки. */
            for (size_t i = 0; i < sizeof(global_functions) / sizeof(global_functions[0]); ++i)
            /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
            { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::iterator it =
                    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                    c->functions.find(global_functions[i].name);
                /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
                if (it == c->functions.end() || it->second.callback != global_functions[i].callback)
                { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
                    return FVM_INVALID_ARGUMENT;
                }
                /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
            }
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            FVM_Value boolean_class, prototype;
            /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
            if (fvm_get_global(c, "Boolean", &boolean_class) != FVM_OK ||
                /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                boolean_class.type != FVM_VALUE_OBJECT ||
                /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                boolean_class.object->resource_kind != BOOLEAN_CLASS ||
                /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                fvm_object_get(c, boolean_class.object, "prototype", &prototype) != FVM_OK ||
                /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                prototype.type != FVM_VALUE_OBJECT ||
                /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                (prototype.object->resource_kind != BOOLEAN_OBJECT &&
                 prototype.object->resource_kind != GENERIC_PRIMITIVE_PROTOTYPE))
            { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
                return FVM_INVALID_ARGUMENT;
            }
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::iterator ctor =
                /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                c->constructors.find("Boolean");
            /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
            if (ctor == c->constructors.end() || ctor->second.callback != boolean_constructor ||
                /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                ctor->second.root != boolean_class.object)
            { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
                return FVM_INVALID_ARGUMENT;
            }
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            FVM_NativeEntry method;
            /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
            if (fvm_lookup_native_method(prototype.object, "valueOf", &method) != FVM_OK ||
                /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                method.callback != boolean_value ||
                /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                fvm_lookup_native_method(prototype.object, "toString", &method) != FVM_OK ||
                /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                method.callback != boolean_string)
            { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
                return FVM_INVALID_ARGUMENT;
            }
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            FVM_Result error_result = fvm_error_validate(c);
            /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
            if (error_result != FVM_OK)
            { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
                return error_result;
            }
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            error_result = fvm_number_validate(c);
            /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
            if (error_result != FVM_OK)
            { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
                return error_result;
            }
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            error_result = fvm_string_validate(c);
            /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
            if (error_result != FVM_OK)
            { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
                return error_result;
            }
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            error_result = fvm_base_validate(c);
            /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
            if (error_result != FVM_OK)
            { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
                return error_result;
            }
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            error_result = fvm_date_validate(c);
            /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
            if (error_result != FVM_OK)
            { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
                return error_result;
            }
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            error_result = fvm_function_validate(c);
            /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
            if (error_result == FVM_OK)
            {
                error_result = fvm_movieclip_validate(c);
            }
            return error_result == FVM_OK ? fvm_geometry_validate(c) : error_result;
            /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
        }
        /* Preserve existing own bindings using the active SWF's case rules, without getters. */
        for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
        {
            if (fvm_property_find(c, c->global->properties, fvm_detail::string(names[i])) !=
                    c->global->properties.end() ||
                fvm_property_find(c, c->global->accessors, fvm_detail::string(names[i])) !=
                    c->global->accessors.end() ||
                fvm_property_find(c, c->global->methods, fvm_detail::string(names[i])) != c->global->methods.end() ||
                fvm_property_find(c, c->constructors, fvm_detail::string(names[i])) != c->constructors.end() ||
                fvm_property_find(c, c->functions, fvm_detail::string(names[i])) != c->functions.end() ||
                fvm_property_find(c, c->stack_functions, fvm_detail::string(names[i])) != c->stack_functions.end() ||
                fvm_property_find(c, c->script_functions, fvm_detail::string(names[i])) != c->script_functions.end())
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        /* Build staged maps before publishing, so allocation errors cannot leave
         * partially installed globals and function registrations. */
        fvm_detail::map<fvm_detail::string, FVM_Value> globals = c->global->properties;
        /* [GC:] Stage constant descriptors and captures before publishing either map. */
        fvm_detail::map<fvm_detail::string, FVM_AccessorEntry> accessors = c->global->accessors;
        fvm_detail::map<fvm_detail::string, FVM_NativeEntry> methods = c->global->methods;
        /* Keep constant attributes atomic with their descriptors and initial values. */
        fvm_detail::map<fvm_detail::string, unsigned int> attributes = c->global->attributes;
        fvm_detail::map<fvm_detail::string, FVM_NativeEntry> functions = c->functions;
        fvm_detail::map<fvm_detail::string, FVM_NativeEntry> constructors = c->constructors;
        methods["ASnative"].callback = math_asnative;
        attributes["ASnative"] = FVM_PROPERTY_DONT_ENUM;
        FVM_Object *math = 0;
        FVM_Result result = fvm_object_create(c, &math);
        if (result != FVM_OK)
        {
            return result;
        }
        math->resource_kind = FVM_RESOURCE_MATH_NAMESPACE;
        for (size_t i = 0; i < sizeof(math_methods) / sizeof(math_methods[0]); ++i)
        {
            FVM_NativeEntry entry;
            entry.callback = math_methods[i].callback;
            math->methods[math_methods[i].name] = entry;
            if (c->swf_loaded)
            {
                math->attributes[math_methods[i].name] = FVM_MATH_LOADED_PROPERTY_FLAGS;
            }
        }
        double values[FVM_MATH_CONSTANT_COUNT];
        if (c->swf_loaded)
        {
            math_loaded_constant_values(values);
        }
        else
        {
            math_constant_values(values);
        }
        for (size_t i = 0; i < FVM_MATH_CONSTANT_COUNT; ++i)
        {
            FVM_Value value;
            fvm_value_number(&value, values[i]);
            math->properties[math_constant_names[i]] = value;
            if (c->swf_loaded)
            {
                math->attributes[math_constant_names[i]] = FVM_MATH_LOADED_PROPERTY_FLAGS;
            }
        }
        FVM_Value value;
        fvm_value_undefined(&value);
        value.type = FVM_VALUE_OBJECT;
        value.object = math;
        globals["Math"] = value;
        const char *constant_names[] = {"NaN", "Infinity"};
        for (size_t i = 0; i < 2; ++i)
        {
            FVM_Object *state = 0;
            result = fvm_object_create(c, &state);
            if (result != FVM_OK)
            {
                return result;
            }
            fvm_value_number(&value, i ? infinity() : nan_value());
            state->properties["value"] = value;
            FVM_AccessorEntry entry;
            entry.getter = i ? global_infinity_get : global_nan_get;
            entry.setter = global_constant_set;
            /* [GC:] Captured state retains host-assigned values across collection/transport. */
            entry.userdata = state;
            entry.root = state;
            accessors[constant_names[i]] = entry;
            attributes[constant_names[i]] = FVM_PROPERTY_DONT_ENUM;
        }
        for (size_t i = 0; i < sizeof(global_functions) / sizeof(global_functions[0]); ++i)
        {
            FVM_NativeEntry entry;
            entry.callback = global_functions[i].callback;
            /* [GC:] URL/timer coercion may call script and collect with rooted arguments/captures. */
            if (fvm_url_collector_callback(entry.callback) || fvm_timers_collector_callback(entry.callback))
            {
                entry.collector_entry = true;
            }
            functions[global_functions[i].name] = entry;
        }
        FVM_Object *boolean_class = 0, *prototype = 0;
        result = fvm_object_create(c, &boolean_class);
        if (result != FVM_OK)
        {
            return result;
        }
        result = fvm_object_create(c, &prototype);
        if (result != FVM_OK)
        {
            return result;
        }
        boolean_class->resource_kind = BOOLEAN_CLASS;
        prototype->resource_kind = c->swf_loaded ? GENERIC_PRIMITIVE_PROTOTYPE : BOOLEAN_OBJECT;
        prototype->resource_result_valid = !c->swf_loaded;
        if (c->swf_loaded)
        {
            fvm_value_undefined(&prototype->resource_result);
        }
        else
        {
            fvm_value_boolean(&prototype->resource_result, 0);
        }
        fvm_value_undefined(&value);
        value.type = FVM_VALUE_OBJECT;
        value.object = prototype;
        boolean_class->properties["prototype"] = value;
        value.object = boolean_class;
        prototype->properties["constructor"] = value;
        globals["Boolean"] = value;
        FVM_NativeEntry constructor, method;
        constructor.callback = boolean_constructor;
        constructor.userdata = boolean_class;
        /* [GC:] Сохраняем захваченный объект как трассируемый корень нативного обработчика. */
        constructor.root = boolean_class;
        constructors["Boolean"] = constructor;
        method.callback = boolean_value;
        prototype->methods["valueOf"] = method;
        if (c->swf_loaded)
        {
            prototype->attributes["valueOf"] = 3;
        }
        method.callback = boolean_string;
        prototype->methods["toString"] = method;
        if (c->swf_loaded)
        {
            prototype->attributes["toString"] = 3;
        }
        result = fvm_error_stage(c, globals, constructors, functions);
        if (result != FVM_OK)
        {
            return result;
        }
        result = fvm_number_stage(c, globals, constructors);
        if (result != FVM_OK)
        {
            return result;
        }
        result = fvm_string_stage(c, globals, constructors);
        if (result != FVM_OK)
        {
            return result;
        }
        result = fvm_date_stage(c, globals, constructors, functions);
        if (result != FVM_OK)
        {
            return result;
        }
        result = fvm_function_stage(c, globals, constructors, functions);
        if (result != FVM_OK)
        {
            return result;
        }
        result = fvm_linked_sound_stage(c, globals);
        if (result != FVM_OK)
        {
            return result;
        }
        attributes["Sound"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_LINKED_SOUND_VERSION;
        result = fvm_movieclip_stage(c, globals, constructors);
        if (result != FVM_OK)
        {
            return result;
        }
        result = fvm_base_stage(c, globals, constructors, functions);
        if (result != FVM_OK)
        {
            return result;
        }
        result = fvm_xml_stage(c, globals);
        if (result != FVM_OK)
        {
            return result;
        }
        attributes["XML"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_XML_CLASS_VERSION;
        attributes["XMLNode"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_XML_CLASS_VERSION;
        result = fvm_loadvars_stage(c, globals);
        if (result != FVM_OK)
        {
            return result;
        }
        attributes["LoadVars"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_LOADVARS_CLASS_VERSION;
        result = fvm_shared_object_stage(c, globals);
        if (result != FVM_OK)
        {
            return result;
        }
        attributes["SharedObject"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_SHARED_OBJECT_CLASS_VERSION;
        result = fvm_connections::stage_xml_socket(c, globals);
        if (result != FVM_OK)
        {
            return result;
        }
        result = fvm_connections::stage_local_connection(c, globals);
        if (result != FVM_OK)
        {
            return result;
        }
        attributes["XMLSocket"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_XML_SOCKET_CLASS_VERSION;
        attributes["System"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_SYSTEM_NAMESPACE_VERSION;
        attributes["LocalConnection"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_LOCAL_CONNECTION_CLASS_VERSION;
        result = fvm_button_stage(c, globals);
        if (result != FVM_OK)
        {
            return result;
        }
        attributes["Button"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_BUTTON_CLASS_VERSION;
        result = fvm_video_stage(c, globals);
        if (result != FVM_OK)
        {
            return result;
        }
        attributes["Video"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_VIDEO_CLASS_VERSION;
        result = fvm_camera::stage(c, globals);
        if (result != FVM_OK)
        {
            return result;
        }
        attributes["Camera"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_CAMERA_CLASS_VERSION;
        result = fvm_microphone::stage(c, globals);
        if (result != FVM_OK)
        {
            return result;
        }
        attributes["Microphone"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_MICROPHONE_CLASS_VERSION;
        result = fvm_net::stage(c, globals);
        if (result != FVM_OK)
        {
            return result;
        }
        attributes["NetConnection"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_NET_CLASS_VERSION;
        attributes["NetStream"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_NET_CLASS_VERSION;
        result = fvm_movie_loader_stage(c, globals);
        if (result != FVM_OK)
        {
            return result;
        }
        attributes["MovieClipLoader"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_MOVIE_LOADER_VERSION_FLAGS;
        /* [GC:] Stage geometry namespace/captures before standard globals are published. */
        result = fvm_geometry_stage(c, globals, constructors);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Object *function_proto = globals["Function"].object->properties["prototype"].object;
        FVM_Value limbo_namespace;
        result = fvm_limbo_namespace(c, &limbo_namespace);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Value table_value;
        result = fvm_table_class(c, function_proto, &table_value);
        if (result != FVM_OK)
        {
            return result;
        }
        globals["Table"] = table_value;
        FVM_Value re_value;
        result = fvm_re_class(c, function_proto, &re_value);
        if (result != FVM_OK)
        {
            return result;
        }
        globals["Re"] = re_value;
        globals["_limbo"] = limbo_namespace;
        attributes["_limbo"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
        /* Function.call/apply retain their actual boxing classes in the graph.
         * A restored function can therefore box this without global installation. */
        FVM_Object *boxing = 0;
        result = fvm_object_create(c, &boxing);
        if (result != FVM_OK)
        {
            return result;
        }
        const char *box_names[] = {"Number", "Boolean", "String"};
        for (size_t i = 0; i < 3; ++i)
        {
            boxing->properties[box_names[i]] = globals[box_names[i]];
        }
        const char *call_names[] = {"call", "apply"};
        for (size_t i = 0; i < 2; ++i)
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
        { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            FVM_NativeEntry &entry = function_proto->methods.find(call_names[i])->second;
            /* [GC:] Сохраняем захваченный объект как трассируемый корень нативного обработчика. */
            entry.root = boxing;
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            entry.userdata = boxing;
            /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
        }

        for (fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::iterator i = constructors.begin();
             i != constructors.end();
             ++i)
        { /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
            if (i->second.root && (i->first == "Object" || i->first == "Array" || i->first == "Boolean" ||
                                   i->first == "Number" || i->first == "String" || i->first == "Error" ||
                                   i->first == "Date" || i->first == "Function" || i->first == "MovieClip"))
            /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
            { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                FVM_Object *klass = i->second.root;
                /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                klass->constructable = i->second;
                /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                klass->invocable = i->second;
                /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                klass->prototype = function_proto;
                /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
            }
        }
        for (fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::iterator i = functions.begin(); i != functions.end();
             ++i)
        {
            fvm_detail::map<fvm_detail::string, FVM_Value>::iterator g = globals.find(i->first);
            if ((i->first == "Number" || i->first == "Boolean" || i->first == "String" || i->first == "Object" ||
                 i->first == "Array" || i->first == "Date" || i->first == "Error" || i->first == "Function") &&
                g != globals.end() && g->second.type == FVM_VALUE_OBJECT && g->second.object->constructable.callback)
            {
                g->second.object->invocable = i->second;
            }
        }
        /* Prepare all lookups before publication: map key construction may
         * allocate. Post-publication links below are pointer assignments only. */
        FVM_Object *text_classes[2] = {0, 0}, *text_prototypes[2] = {0, 0};
        const char *text_names[] = {"TextFormat", "TextField"};
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        FVM_Object *object_proto =
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            constructors.find("Object")->second.root->properties.find("prototype")->second.object;
        FVM_Object *stage = 0;
        result = fvm_object_create(c, &stage);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_ObjectRootScope stage_root(c, stage);
        result = fvm_prepare_avm1_stage(c, stage, object_proto);
        if (result != FVM_OK)
        {
            return result;
        }
        fvm_value_undefined(&value);
        value.type = FVM_VALUE_OBJECT;
        value.object = stage;
        globals["Stage"] = value;
        attributes["Stage"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY | FVM_STAGE_SWF5;
        for (size_t i = 0; i < 2; ++i)
        {
            fvm_detail::map<fvm_detail::string, FVM_Value>::iterator text = globals.find(text_names[i]);
            if (text != globals.end() && text->second.type == FVM_VALUE_OBJECT &&
                text->second.object->resource_kind == (i == 0 ? 1003 : 1004))
            {
                text_classes[i] = text->second.object;
                fvm_detail::map<fvm_detail::string, FVM_Value>::iterator prototype =
                    text_classes[i]->properties.find("prototype");
                if (prototype != text_classes[i]->properties.end() && prototype->second.type == FVM_VALUE_OBJECT)
                {
                    text_prototypes[i] = prototype->second.object;
                }
            }
        }
        /* [GC:] Capture the staged builtin prototype before publishing; no callback or allocation follows. */
        FVM_Object *array_builtin_prototype =
            constructors.find("Array")->second.root->properties.find("prototype")->second.object;
        c->global->properties.swap(globals);
        c->global->accessors.swap(accessors);
        c->global->methods.swap(methods);
        c->global->attributes.swap(attributes);
        c->functions.swap(functions);
        c->constructors.swap(constructors);
        fvm_gc_registry_rebuild(c->native_function_refs, c->functions);
        fvm_gc_registry_rebuild(c->native_constructor_refs, c->constructors);
        c->array_builtin_prototype = array_builtin_prototype;
        /* [GC:] Publish the staged original Object prototype with the constructor transaction. */
        c->object_builtin_prototype = object_proto;
        c->standard_library = true;
        for (size_t i = 0; i < 2; ++i)
        {
            if (text_classes[i] && !text_classes[i]->prototype)
            {
                text_classes[i]->prototype = function_proto;
            }
            if (text_prototypes[i] && !text_prototypes[i]->prototype)
            {
                text_prototypes[i]->prototype = object_proto;
            }
        }
        return FVM_OK;
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
