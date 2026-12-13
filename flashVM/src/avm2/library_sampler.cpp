/* Copyright (c) 2026 bhgv
 * [GC:] EN: Publish native sample snapshots and inspect verified AVM2 invocation counts.
 * RU: Публиковать снимки профилирования и читать счётчики вызовов проверенного AVM2.
 */
#include "activation.hpp"
#include "bound_method.hpp"
#include "class_layout.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/sampler_state.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/base_state.hpp"
#include <limits>

FVM_Result fvm_avm2_enumerate_own(FVM_Context *, FVM_Object *, bool, FVM_ExecutionWorkScope &, FVM_Object **);

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Avoid sampling allocations required to read the current report.
 * RU: Исключить выделения памяти при чтении самого отчёта. */
class SamplingSnapshot
{
    FVM_Context &context_; /* Owner of the captured session. */
    bool resume_;          /* Whether recording must restart on scope exit. */

  public:

    /* EN: Pause the session for the duration of this snapshot.
     * RU: Приостановить сеанс на время построения снимка. */
    explicit SamplingSnapshot(FVM_Context &context) : context_(context), resume_(fvm_sampler_active(context))
    {
        fvm_sampler_pause(context_);
    }

    /* EN: Restore prior recording mode. RU: Восстановить прежний режим записи. */
    ~SamplingSnapshot()
    {
        if (resume_)
        {
            fvm_sampler_start(context_);
        }
    }
};


/* [GC:] EN: Materialize one copied frame label in a rooted StackFrame.
 * RU: Поместить скопированное имя вызова в удерживаемый StackFrame. */
FVM_Result stack_value(FVM_Context *context, const char *label, FVM_Value &out)
{
    FVM_Result result = new_library_value(context, NativeStackFrame, out);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object *frame = out.object;
    FVM_ObjectRootScope root(context, frame);
    FVM_Value name;
    fvm_value_string(&name, *label ? label : "<anonymous>");
    result = fvm_native_result(context, FVM_OK, &name);
    if (result == FVM_OK)
    {
        frame->indexed[LibraryFirst] = name;
        frame->indexed[LibrarySecond] = object(0);
        frame->indexed[LibraryThird] = number(0);
    }
    return result;
}


/* [GC:] EN: Convert a private captured record into its exact AS3 sample class.
 * RU: Преобразовать закрытую запись в соответствующий класс выборки AS3. */
FVM_Result sample_value(Script &script, const FVM_SampleData &sample, FVM_Value &out)
{
    FVM_Context *context = script.context;
    const GlobalNative id = sample.kind == FVM_SampleAllocation ? NativeNewObjectSample :
        sample.kind == FVM_SampleRelease ? NativeDeleteObjectSample : NativeSample;
    FVM_Result result = new_library_value(context, id, out);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object *value = out.object;
    FVM_ObjectRootScope root(context, value);
    value->indexed[LibraryFirst] = number(sample.time);
    FVM_Object *array = 0;
    result = fvm_array_create_like(context, 0, sample.depth, &array, true);
    if (result != FVM_OK)
    {
        return result;
    }
    value->indexed[LibrarySecond] = object(array);
    for (size_t i = 0; result == FVM_OK && i < sample.depth; ++i)
    {
        FVM_Value frame;
        result = stack_value(context, sample.stack[i], frame);
        if (result == FVM_OK)
        {
            array->indexed[i] = frame;
        }
    }
    if (id == NativeNewObjectSample || id == NativeDeleteObjectSample)
    {
        value->indexed[LibraryThird] = number(static_cast<double>(sample.id));
        value->indexed[LibraryFourth] = number(static_cast<double>(sample.size));
    }
    if (result == FVM_OK && id == NativeNewObjectSample)
    {
        FVM_Object *allocated = fvm_sampler_object(*context, sample.id);
        const FVM_Value target = object(allocated);
        const Instance authored = instance(script.movie, target);
        if (authored.index != FVM_AVM2_NO_CLASS)
        {
            value->indexed[LibraryFifth] = script.movie.classes[authored.index].scope.back();
        }
        else
        {
            const unsigned int kind = allocated ? allocated->resource_kind : FVM_RESOURCE_PLAIN_OBJECT;
            const GlobalNative native = kind == FVM_RESOURCE_ARRAY ? NativeArray :
                kind == FVM_RESOURCE_AVM2_FUNCTION ? NativeFunction :
                kind == FVM_RESOURCE_AVM2_BYTE_ARRAY ? NativeByteArray : NativeObject;
            FVM_Value type;
            result = script.read_class(native, type);
            if (result == FVM_OK)
            {
                value->indexed[LibraryFifth] = type;
            }
        }
    }
    return result;
}


/* [GC:] EN: Provide an independent Array for the immutable prefix of copied samples.
 * RU: Предоставить отдельный Array для неизменяемого префикса скопированных выборок. */
FVM_Result samples(Script &script, FVM_Value &out)
{
    FVM_Context *context = script.context;
    SamplingSnapshot snapshot(*context);
    const size_t count = fvm_sampler_count(*context);
    FVM_Object *array = 0;
    FVM_Result result = fvm_array_create_like(context, 0, count, &array, true);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, array);
    for (size_t i = 0; result == FVM_OK && i < count; ++i)
    {
        FVM_SampleData sample;
        if (!fvm_sampler_read(*context, i, sample))
        {
            return FVM_ERROR;
        }
        FVM_Value item;
        result = sample_value(script, sample, item);
        if (result == FVM_OK)
        {
            array->indexed[i] = item;
        }
    }
    if (result == FVM_OK)
    {
        out = object(array);
    }
    return result;
}


/* EN: Locate one public or class-package authored trait without calling it.
 * RU: Найти открытый либо пакетный авторский член без его вызова. */
const ClassTraits *sampler_trait(const FVM_AVM2Movie &movie, const FVM_Value &receiver, const FVM_Value &qname)
{
    if (!library_instance(movie.owner, qname, QNameValueType))
    {
        return 0;
    }
    const FVM_Value uri = load_slot(qname.object, LibraryFirst);
    const FVM_Value name = load_slot(qname.object, LibrarySecond);
    const size_t static_class = class_index(movie, receiver);
    size_t index = static_class == FVM_AVM2_NO_CLASS ? instance(movie, receiver).index : static_class;
    while (index != FVM_AVM2_NO_CLASS)
    {
        const Class &klass = movie.classes[index];
        const MemberLayout &layout = static_class == FVM_AVM2_NO_CLASS ? klass.instance : klass.statics;
        const TraitKey public_key = {movie.public_namespace, name.string, fvm_value_string_size(&name)};
        if (uri.type == FVM_VALUE_NULL || !fvm_value_string_size(&uri))
        {
            const fvm_detail::map<TraitKey, ClassTraits>::const_iterator match = layout.members.find(public_key);
            if (match != layout.members.end())
            {
                return &match->second;
            }
        }
        index = klass.base_class;
    }
    return 0;
}


/* EN: Sample a method, getter or setter by its Player 9 selector.
 * RU: Найти счётчик метода, геттера или сеттера по селектору Player 9. */
size_t invocation_member(const FVM_AVM2Movie &movie, const FVM_Value &receiver, const FVM_Value &name, double selector)
{
    if (selector == 0 && (name.type == FVM_VALUE_NULL || name.type == FVM_VALUE_UNDEFINED))
    {
        return sampled_method(movie, receiver);
    }
    const ClassTraits *trait = sampler_trait(movie, receiver, name);
    if (!trait)
    {
        return FVM_AVM2_NO_METHOD;
    }
    if (selector == 0 && trait->read.binding == MethodBinding)
    {
        return trait->read.target;
    }
    if (selector == 1 && trait->read.binding == GetterBinding)
    {
        return trait->read.target;
    }
    return selector == 2 && trait->write.binding == SetterBinding ? trait->write.target : FVM_AVM2_NO_METHOD;
}


/* [GC:] EN: Append a QName for a public local name into a rooted Array.
 * RU: Добавить QName открытого имени в удерживаемый Array. */
FVM_Result append_name(FVM_Context *context, FVM_Object &array, size_t index, const FVM_Value &name)
{
    FVM_Value qualified;
    FVM_Result result = new_library_value(context, NativeQName, qualified);
    if (result == FVM_OK)
    {
        FVM_ObjectRootScope root(context, qualified.object);
        FVM_Value local = name;
        result = fvm_native_result(context, FVM_OK, &local);
        if (result == FVM_OK)
        {
            fvm_value_string(&qualified.object->indexed[LibraryFirst], "");
            qualified.object->indexed[LibrarySecond] = local;
            array.indexed[index] = qualified;
        }
    }
    return result;
}


/* [GC:] EN: Enumerate own dynamic and public authored names without invoking accessors.
 * RU: Перечислить собственные динамические и открытые авторские имена без вызова аксессоров. */
FVM_Result member_names(Script &script, const FVM_Value &receiver, bool instance_names, FVM_Value &out)
{
    if (receiver.type != FVM_VALUE_OBJECT || !receiver.object || receiver.object->owner != script.context)
    {
        out = object(0);
        return FVM_OK;
    }
    const FVM_AVM2Movie &movie = script.movie;
    const size_t klass = class_index(movie, receiver);
    const Instance target = klass == FVM_AVM2_NO_CLASS ? instance(movie, receiver) : Instance();
    FVM_Object *keys = 0;
    FVM_Result result = fvm_avm2_enumerate_own(script.context, target.storage ? target.storage : receiver.object,
                                             target.storage != 0, script.work, &keys);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope keys_root(script.context, keys);
    const size_t index = klass != FVM_AVM2_NO_CLASS ? klass : target.index;
    const MemberLayout *layout = index == FVM_AVM2_NO_CLASS ? 0 :
        klass == FVM_AVM2_NO_CLASS || instance_names ? &movie.classes[index].instance : &movie.classes[index].statics;
    typedef fvm_detail::map<TraitKey, ClassTraits> Traits;
    size_t count = keys->indexed.size();
    if (layout)
    {
        for (Traits::const_iterator i = layout->members.begin(); i != layout->members.end(); ++i)
        {
            count += i->first.space == movie.public_namespace ? 1 : 0;
        }
    }
    FVM_Object *array = 0;
    result = fvm_array_create_like(script.context, 0, count, &array, true);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(script.context, array);
    size_t at = 0;
    for (Slots::const_iterator i = keys->indexed.begin(); result == FVM_OK && i != keys->indexed.end(); ++i)
    {
        result = append_name(script.context, *array, at++, i->second);
    }
    if (layout)
    {
        for (Traits::const_iterator i = layout->members.begin(); result == FVM_OK && i != layout->members.end(); ++i)
        {
            if (i->first.space == movie.public_namespace)
            {
                FVM_Value name;
                result = fvm_value_string_bytes(&name, i->first.text, i->first.length);
                if (result == FVM_OK)
                {
                    result = append_name(script.context, *array, at++, name);
                }
            }
        }
    }
    if (result == FVM_OK)
    {
        out = object(array);
    }
    return result;
}
}


/* [GC:] EN/RU: See native_library.hpp. / См. native_library.hpp. */
FVM_Result LibraryOperation::sampler(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out)
{
    Script &script = frame_.script_;
    FVM_Context &context = *script.context;
    fvm_value_undefined(&out);
    switch (id)
    {
    case NativeClearSamples:
        fvm_sampler_clear(context);
        return FVM_OK;
    case NativeStartSampling:
        return fvm_sampler_start(context);
    case NativePauseSampling:
        fvm_sampler_pause(context);
        return FVM_OK;
    case NativeStopSampling:
        fvm_sampler_stop(context);
        return FVM_OK;
    case NativeGetSamples:
        return samples(script, out);
    case NativeGetSampleCount:
        fvm_value_number(&out, static_cast<double>(fvm_sampler_count(context)));
        return FVM_OK;
    case NativeGetSize:
        if (args->type == FVM_VALUE_OBJECT && args->object && args->object->owner == &context)
        {
            fvm_value_number(&out, static_cast<double>(fvm_sampler_object_size(*args->object)));
        }
        else
        {
            fvm_value_number(&out, args->type == FVM_VALUE_STRING ? static_cast<double>(fvm_value_string_size(args)) : 0);
        }
        return FVM_OK;
    case NativeGetMemberNames:
    {
        FVM_Value enabled;
        fvm_value_boolean(&enabled, 0);
        if (count > 1)
        {
            enabled = args[1];
            const FVM_Result result = coerce(script.context, enabled, BooleanType);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        return member_names(script, args[0], enabled.boolean != 0, out);
    }
    case NativeIsGetterSetter:
    {
        const ClassTraits *trait = sampler_trait(script.movie, args[0], args[1]);
        fvm_value_boolean(&out, trait && (trait->read.binding == GetterBinding || trait->write.binding == SetterBinding));
        return FVM_OK;
    }
    default:
        break;
    }
    FVM_Value selector, key;
    fvm_value_undefined(&key);
    if (count > 1)
    {
        key = args[1];
    }
    fvm_value_number(&selector, id == NativeGetGetterInvocationCount ? 1 : id == NativeGetSetterInvocationCount ? 2 : 0);
    if (id == NativeSamplerInvocationCount)
    {
        selector = args[2];
        const FVM_Result result = frame_.coerce_operand(selector, UIntType, FVM_AVM2_NO_CLASS);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    const size_t method = invocation_member(script.movie, args[0], key, selector.number);
    fvm_value_number(&out, method == FVM_AVM2_NO_METHOD ? -1.0 : static_cast<double>(script.movie.methods[method].invocations));
    return FVM_OK;
}
}
