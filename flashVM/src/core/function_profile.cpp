/* Copyright (c) 2026 bhgv
 * EN: Report inclusive activation time independently of FlashVM's body engine.
 * RU: Учитывать полное время активации независимо от движка исполнения FlashVM.
 */
#include "function_profile.hpp"
#include "instruction_profile.h"
#include "../../ports/channel_sync.h"
#include "../../ports/monotonic_port.h"
#include <cstring>

#define FVM_FUNCTION_PROFILE_FNV_OFFSET ((static_cast<uint64_t>(0xcbf29ce4UL) << 32) | 0x84222325UL)
#define FVM_FUNCTION_PROFILE_FNV_PRIME ((static_cast<uint64_t>(0x100UL) << 32) | 0x1b3UL)

bool fvm_function_profiling;         /* Frozen once the hosted player launches. */
static FVM_PortSync *profile_lock;  /* Process-local synchronization, allocated on request. */
static FVM_FunctionProfile profile; /* Protected by profile_lock. */


/* EN/RU: See instruction_profile.h. / См. instruction_profile.h. */
extern "C" int fvm_function_profile_start(void)
{
    if (!profile_lock)
    {
        profile_lock = fvm_port_sync_create();
    }
    fvm_function_profiling = profile_lock != NULL;
    return fvm_function_profiling;
}


/* EN: Sample the portable monotonic clock in whole nanoseconds.
 * RU: Снять переносимое монотонное время в целых наносекундах. */
static uint64_t now_ns()
{
    double milliseconds;
    return fvm_port_monotonic_ms(&milliseconds) && milliseconds > 0.0 ?
        static_cast<uint64_t>(milliseconds * 1000000.0) : 0;
}


/* EN: Hash immutable bytecode to distinguish equal names and anonymous bodies in one capture.
 * RU: Хешировать неизменный байткод, чтобы различать одинаковые имена и анонимные тела. */
static uint64_t body_identity(const FVM_ScriptFunction &function)
{
    uint64_t hash = FVM_FUNCTION_PROFILE_FNV_OFFSET;
    for (size_t i = 0; i < function.body.size(); ++i)
    {
        hash = (hash ^ function.body[i]) * FVM_FUNCTION_PROFILE_FNV_PRIME;
    }
    return hash;
}


/* [GC:] EN: Inspect ordinary owned property slots for a function's binding.
 * This observation runs on the context owner and never executes accessors.
 * RU: Найти имя привязки функции в полях объекта у владельца.
 * Наблюдение не исполняет аксессоры. */
static const char *profile_binding(const FVM_Object *value, const FVM_Object *callee)
{
    static const char temporary[] = "__fir1$"; /* Compiler-private aliases of the same Function. */
    if (value && callee)
    {
        for (fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator property =
                 value->properties.begin(); property != value->properties.end(); ++property)
        {
            if (property->second.type == FVM_VALUE_OBJECT && property->second.object == callee &&
                std::strncmp(property->first.c_str(), temporary, sizeof(temporary) - 1) != 0)
            {
                return property->first.c_str();
            }
        }
    }
    return NULL;
}


/* EN/RU: See function_profile.hpp. / См. function_profile.hpp. */
const char *fvm_script_binding_name(FVM_Context *context, const FVM_Object *callee,
    const FVM_Object *receiver, const FVM_Object *base_clip, const FVM_Object *caller_locals)
{
    const FVM_Object *scopes[] = {receiver, base_clip, caller_locals, context->global};
    for (unsigned i = 0; i < sizeof(scopes) / sizeof(scopes[0]); ++i)
    {
        const char *binding = profile_binding(scopes[i], callee);
        if (binding)
        {
            return binding;
        }
    }
    return "";
}


/* EN/RU: See function_profile.hpp. / См. function_profile.hpp. */
const char *fvm_script_call_name(FVM_Context *context, const fvm_detail::string &name,
    const FVM_Object *callee, const FVM_Object *receiver, const FVM_Object *base_clip,
    const FVM_Object *caller_locals)
{
    return name == "<function>" ? fvm_script_binding_name(context, callee, receiver, base_clip, caller_locals) :
        name.c_str();
}


/* EN/RU: See function_profile.hpp. / См. function_profile.hpp. */
FVM_FunctionProfileScope::FVM_FunctionProfileScope(FVM_Context *context, const fvm_detail::string &name,
    const FVM_ScriptFunction &function, const FVM_Object *callee,
    const FVM_Object *receiver, const FVM_Object *base_clip) : slot_(FVM_FUNCTION_PROFILE_NONE), started_(0)
{
    if (fvm_function_profiling)
    {
        uint64_t site = body_identity(function);
        const char *label = fvm_script_call_name(context, name, callee, receiver, base_clip);
        fvm_port_sync_lock(profile_lock);
        slot_ = fvm_function_profile_site(&profile, "avm1", label, site);
        fvm_port_sync_unlock(profile_lock);
        if (slot_ != FVM_FUNCTION_PROFILE_NONE)
        {
            started_ = now_ns();
        }
    }
}


/* EN/RU: See function_profile.hpp. / См. function_profile.hpp. */
FVM_FunctionProfileScope::~FVM_FunctionProfileScope()
{
    if (started_)
    {
        uint64_t finished = now_ns();
        if (finished >= started_)
        {
            fvm_port_sync_lock(profile_lock);
            fvm_function_profile_add(&profile, slot_, finished - started_);
            fvm_port_sync_unlock(profile_lock);
        }
    }
}


/* EN/RU: See function_profile_store.h. / См. function_profile_store.h. */
extern "C" void fvm_function_profile_read(FVM_FunctionProfileSample *out)
{
    if (!profile_lock)
    {
        fvm_function_profile_copy(NULL, out);
        return;
    }
    fvm_port_sync_lock(profile_lock);
    fvm_function_profile_copy(&profile, out);
    fvm_port_sync_unlock(profile_lock);
}


/* EN/RU: See instruction_profile.h. / См. instruction_profile.h. */
extern "C" void fvm_function_profile_report(void)
{
    if (profile_lock)
    {
        fvm_function_profile_emit(&profile, "flashvm");
        fvm_port_sync_destroy(profile_lock);
        profile_lock = NULL;
        fvm_function_profiling = false;
    }
}
