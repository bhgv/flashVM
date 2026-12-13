/* Copyright (c) 2026 bhgv
 * [GC:] EN: Share native global dispatch between ABC and reflected Function values.
 * RU: Общий вызов нативных функций из ABC и значений Function, полученных рефлексией.
 */
#include "native_library.hpp"
#include "global_functions.hpp"
#include "activation.hpp"
#include "bound_method.hpp"
#include "builtin_names.hpp"
#include "core_members.hpp"
#include "global_number.hpp"
#include "reflection.hpp"
#include "timer.hpp"
#include "uri_utilities.hpp"

namespace fvm_avm2
{

/* EN/RU: See global_functions.hpp. / См. global_functions.hpp. */
bool global_function(GlobalNative id)
{
    return id == NativeTrace || is_number_utility(id) || is_timer_utility(id) ||
        is_reflection_utility(id) || is_uri_utility(id) || library_function(id);
}


/* EN/RU: See global_functions.hpp. / См. global_functions.hpp. */
GlobalNative bound_global_function(const FVM_Value &name)
{
    if (core_name(name, "trace"))
    {
        return NativeTrace;
    }
    const GlobalNative number = number_utility(name);
    if (number != NoNative)
    {
        return number;
    }
    const GlobalNative timer = timer_utility(name);
    if (timer != NoNative)
    {
        return timer;
    }
    const GlobalNative library = library_bound_function(name);
    if (library != NoNative)
    {
        return library;
    }
    const GlobalNative reflect = reflection_utility(name);
    return reflect != NoNative ? reflect : uri_utility(name, PublicPackage | UtilsPackage);
}


/* [GC:] EN/RU: See global_functions.hpp. / См. global_functions.hpp. */
FVM_Result bind_global_function(Script &script, GlobalNative id, FVM_Value &out)
{
    if (is_number_utility(id))
    {
        return bind_number_utility(script, id, out);
    }
    if (is_timer_utility(id))
    {
        return bind_timer_utility(script, id, out);
    }
    if (is_reflection_utility(id))
    {
        return bind_reflection(script, id, out);
    }
    if (library_function(id))
    {
        FVM_Value key;
        fvm_value_string(&key, library_function_name(id));
        return bind_core_method(script, script.global(), key, library_function_arity(id), out);
    }
    FVM_Value key;
    fvm_value_string(&key, id == NativeTrace ? "trace" : uri_utility_name(id));
    return bind_core_method(script, script.global(), key, id == NativeTrace ? 0 : 1, out);
}


/* [GC:] EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::call_global_function(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out)
{
    if (id == NativeTrace)
    {
        fvm_value_undefined(&out);
        return trace_values(count, args);
    }
    if (is_number_utility(id))
    {
        return call_number_utility(id, count, args, out);
    }
    if (is_timer_utility(id))
    {
        return TimerOperation(*this).utility(id, count, args, out);
    }
    if (is_reflection_utility(id))
    {
        return ReflectionOperation(*this).call(id, count, args, out);
    }
    return library_function(id) ? LibraryOperation(*this).global(id, count, args, out) :
        call_uri_utility(id, count, args, out);
}
}
