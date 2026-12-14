/* Copyright (c) 2026 bhgv
 * [GC:] EN: Invoke checked AMF3 interface methods and retain their emitted fields.
 * RU: Вызывать проверенные методы интерфейсов AMF3 и хранить переданные ими поля.
 */
#include "amf_contracts.hpp"
#include "activation.hpp"
#include "amf3_ids.h"
#include "byte_array.hpp"
#include "class_layout.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "library_values.hpp"
#include "library_services.hpp"
#include "scene.hpp"
#include "prepare.hpp"
#include "reader.hpp"
#include "native_library.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/string_internal.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{
namespace
{

struct ContractMethod
{
    unsigned int mask; /* Declaring interface. */
    const char *name;  /* Public implementation name. */
    Type first;        /* First (or only) parameter. */
    Type second;       /* Second parameter, or VoidType. */
};

const ContractMethod Methods[] = {
    {AmfOutputContract, "writeDynamicProperty", StringType, AnyType},
    {AmfWriterContract, "writeDynamicProperties", ObjectType, IDynamicPropertyOutputType},
    {AmfExternalContract, "readExternal", DataInputType, VoidType},
    {AmfExternalContract, "writeExternal", DataOutputType, VoidType}
};

/* EN: Borrow an on-stack codec only during its guest callback.
 * RU: Заимствовать локальный объект кодека только на время вызова гостя. */
class ActiveView
{
    FVM_Object &view_; /* Rooted, with a pointer valid only during the call. */
    ActiveView(const ActiveView &);
    ActiveView &operator=(const ActiveView &);

  public:

    /* EN: Bind rooted view to live state. / RU: Связать удерживаемый view с действующим состоянием. */
    ActiveView(FVM_Object &view, void *state) : view_(view) { view_.resource = state; }

    /* EN: Revoke the saved guest view. / RU: Закрыть сохранённый объект потока. */
    ~ActiveView() { view_.resource = 0; }
};


/* EN: Resolve an exact public method on index within movie, including inherited methods.
 * RU: Найти точный открытый метод класса index из movie с учётом наследования. */
const ClassMember *implementation(const FVM_AVM2Movie &movie, size_t index, const char *name)
{
    const TraitKey key = {movie.public_namespace, name, std::strlen(name)};
    const ClassMember *member = named_member(movie, index, FVM_AVM2_NO_CLASS, key, ReadMember);
    return member && member->binding == MethodBinding ? member : 0;
}
}


/* EN/RU: See amf_contracts.hpp. / См. amf_contracts.hpp. */
unsigned int amf_contract(GlobalNative id)
{
    switch (id)
    {
    case NativeIDynamicPropertyOutput: return AmfOutputContract;
    case NativeIDynamicPropertyWriter: return AmfWriterContract;
    case NativeIExternalizable: return AmfExternalContract;
    default: return 0;
    }
}


/* EN/RU: See amf_contracts.hpp. / См. amf_contracts.hpp. */
bool amf_implements(FVM_Context *context, const FVM_Value &value, Type type)
{
    const unsigned int mask = type == IDynamicPropertyWriterType ? AmfWriterContract :
        type == IExternalizableType ? AmfExternalContract : AmfOutputContract;
    const FVM_AVM2Movie *domain = instance_domain(context, value);
    const size_t index = domain ? instance(*domain, value).index : FVM_AVM2_NO_CLASS;
    return index != FVM_AVM2_NO_CLASS && (domain->classes[index].amf_interfaces & mask);
}


/* EN: Check parameter and return types from ABC before method bodies are linked.
 * RU: Проверить типы параметров и результата из ABC до связывания тел методов. */
FVM_Result bind_amf_contracts(Linker &linker, size_t index)
{
    const FVM_AVM2Movie &movie = linker.movie;
    for (size_t i = 0; i < sizeof(Methods) / sizeof(*Methods); ++i)
    {
        const ContractMethod &contract = Methods[i];
        if (!(movie.classes[index].amf_interfaces & contract.mask))
        {
            continue;
        }
        const ClassMember *member = implementation(movie, index, contract.name);
        if (!member)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const Method &method = movie.methods[member->target];
        const Block &block = *linker.blocks[movie.entries[method.entry].block];
        const FVM_ABCMethod &signature = block.signatures[member->target - block.base];
        const Type expected[] = {VoidType, contract.first, contract.second};
        const size_t count = contract.second == VoidType ? 1 : 2;
        if (signature.parameters != count || signature.optional)
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_ABCReader parameters(block.source.data, block.source.size, signature.parameter_types);
        unsigned long name = signature.return_type;
        for (size_t parameter = 0; parameter <= count; ++parameter)
        {
            if (parameter && !parameters.number(name))
            {
                return FVM_INVALID_ARGUMENT;
            }
            Type type;
            size_t klass;
            const FVM_Result status = resolve_type(linker, block, name, type, klass);
            if (status != FVM_OK || type != expected[parameter])
            {
                return status != FVM_OK ? status : FVM_INVALID_ARGUMENT;
            }
        }
    }
    return FVM_OK;
}


/* EN: Retain the canonical ID of an exact AMF interface namespace URI.
 * RU: Сохранить канонический номер пространства по точному URI интерфейса AMF. */
void link_amf_namespace(FVM_AVM2Movie &movie, const FVM_Value &uri, size_t space)
{
    if (core_name(uri, "flash.net:IDynamicPropertyOutput"))
    {
        movie.amf_output_namespace = space;
    }
    else if (core_name(uri, "flash.net:IDynamicPropertyWriter"))
    {
        movie.amf_writer_namespace = space;
    }
    else if (core_name(uri, "flash.utils:IExternalizable"))
    {
        movie.amf_external_namespace = space;
    }
}


/* EN: Check whether a qualified method may dispatch to the public implementation.
 * RU: Проверить допустимость вызова открытой реализации по имени интерфейса. */
bool amf_alias(const FVM_AVM2Movie &movie, unsigned int mask, const TraitKey &key)
{
    const size_t spaces[] = {movie.amf_output_namespace, movie.amf_writer_namespace,
        movie.amf_external_namespace, movie.amf_external_namespace};
    FVM_Value name;
    fvm_value_string_bytes(&name, key.text, key.length);
    for (size_t i = 0; i < sizeof(Methods) / sizeof(*Methods); ++i)
    {
        if (spaces[i] && spaces[i] == key.space && (mask & Methods[i].mask) && core_name(name, Methods[i].name))
        {
            return true;
        }
    }
    return false;
}


/* EN: Recognize the one qualified IDynamicPropertyOutput member of a codec view.
 * RU: Распознать единственный квалифицированный метод IDynamicPropertyOutput потока кодека. */
bool amf_dynamic_output_key(const FVM_AVM2Movie &movie, size_t space, const FVM_Value &name)
{
    return movie.amf_output_namespace && space == movie.amf_output_namespace && core_name(name, Methods[0].name);
}


/* EN/RU: See amf_contracts.hpp. / См. amf_contracts.hpp. */
FVM_Value dynamic_property_writer(const FVM_Object &encoding)
{
    FVM_Value value;
    default_value(ObjectType, value);
    return encoding.resource_result_valid ? encoding.resource_result : value;
}


/* EN/RU: See amf_contracts.hpp. / См. amf_contracts.hpp. */
FVM_Result set_dynamic_property_writer(FVM_Object &encoding, const FVM_Value &value)
{
    FVM_Value typed = value;
    if (coerce(encoding.owner, typed, IDynamicPropertyWriterType) != FVM_OK)
    {
        return raise_error(encoding.owner, NativeTypeError, "Expected IDynamicPropertyWriter", FVM_AVM2_COERCION_ERROR);
    }
    encoding.resource_result = typed;
    encoding.resource_result_valid = true;
    return FVM_OK;
}


/* [GC:] EN: Run the writer on value with a scoped output and return the collected fields in out.
 * RU: Вызвать обработчик для value с временным потоком и вернуть собранные поля в out. */
FVM_Result collect_amf_properties(Script &script, const FVM_Value &writer, const FVM_Value &value,
                                  size_t available, unsigned int depth, FVM_Value &out, size_t &used)
{
    const size_t index = instance(script.movie, writer).index;
    const ClassMember *member = index == FVM_AVM2_NO_CLASS ? 0 : implementation(script.movie, index, Methods[1].name);
    if (!member)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Result status = new_library_value(script.context, NativeDynamicPropertyOutput, out);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(script.context, out.object);
    size_t remaining = available;
    ActiveView view(*out.object, &remaining);
    const FVM_Value args[] = {value, out};
    FVM_Value ignored;
    const Method &method = script.movie.methods[member->target];
    Script owner(script.context, script.movie, method.entry, script.root, script.work);
    status = Activation::invoke(owner, member->target, writer, 2, args, available, depth, ignored,
                                script.movie.classes[method.klass].scope.begin());
    used = available - remaining;
    return status;
}

/* [GC:] EN: Find the registered alias for an ordinary externalizable instance.
 * RU: Найти зарегистрированный псевдоним обычного экземпляра IExternalizable. */
FVM_Result external_alias(Script &script, const FVM_Value &value, FVM_Value &out)
{
    const size_t index = instance(script.movie, value).index;
    FVM_Object *aliases = class_aliases(script.context);
    if (!aliases || index == FVM_AVM2_NO_CLASS || script.movie.classes[index].base != NativeObject ||
        !(script.movie.classes[index].amf_interfaces & AmfExternalContract))
    {
        return FVM_UNSUPPORTED;
    }
    const FVM_Object *token = script.movie.classes[index].scope.back().object;
    const fvm_movieclip_storage::Properties &entries = aliases->properties;
    for (fvm_movieclip_storage::Properties::const_iterator i = entries.begin(); i != entries.end(); ++i)
    {
        const FVM_Result status = script.work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        if (!i->first.empty() && i->second.object == token)
        {
            return fvm_value_string_bytes(&out, i->first.data(), i->first.size());
        }
    }
    return FVM_UNSUPPORTED;
}


/* [GC:] EN: Construct only an explicitly registered class with the expected interface.
 * RU: Создать только явно зарегистрированный класс с нужным интерфейсом. */
FVM_Result new_external_value(Script &script, const FVM_Value &alias, size_t available, unsigned int depth, FVM_Value &out)
{
    FVM_Object *aliases = class_aliases(script.context);
    if (!aliases || !fvm_string_size(alias))
    {
        return FVM_UNSUPPORTED;
    }
    const fvm_detail::string name(alias.string, fvm_string_size(alias));
    const fvm_movieclip_storage::Properties::const_iterator found = aliases->properties.find(name);
    if (found == aliases->properties.end())
    {
        return FVM_UNSUPPORTED;
    }
    const FVM_Value token = found->second;
    const size_t index = class_index(script.movie, token);
    if (index == FVM_AVM2_NO_CLASS || script.movie.classes[index].base != NativeObject ||
        !(script.movie.classes[index].amf_interfaces & AmfExternalContract))
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Object *node = 0;
    FVM_Result status = fvm_object_create(script.context, &node);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(script.context, node);
    FVM_ObjectRootScope class_root(script.context, token.object);
    status = construct_instance(script, node, index, 0, 0, available, depth, &token);
    if (status == FVM_OK)
    {
        out = fvm_movieclip_storage::object(node);
    }
    return status;
}


/* [GC:] EN: Revoke the binary view when readExternal or writeExternal returns.
 * RU: Закрыть двоичный поток после возврата readExternal или writeExternal. */
FVM_Result call_external_method(Script &script, const FVM_Value &value, AmfStream &stream,
                                bool input, size_t available, unsigned int depth)
{
    const size_t index = instance(script.movie, value).index;
    const ClassMember *member = index == FVM_AVM2_NO_CLASS ? 0 :
        implementation(script.movie, index, input ? "readExternal" : "writeExternal");
    if (!member)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Value view;
    const FVM_Result status = new_library_value(script.context, input ? NativeObjectInput : NativeObjectOutput, view);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(script.context, view.object);
    ActiveView active(*view.object, &stream);
    FVM_Value ignored;
    const Method &method = script.movie.methods[member->target];
    Script owner(script.context, script.movie, method.entry, script.root, script.work);
    return Activation::invoke(owner, member->target, value, 1, &view, available, depth, ignored,
                              script.movie.classes[method.klass].scope.begin());
}


/* EN/RU: See amf_contracts.hpp. / См. amf_contracts.hpp. */
FVM_Result read_amf_stream(FVM_Object &view, GlobalNative id, const FVM_Value &key, FVM_Value &out)
{
    if (!core_name(key, "endian") && !core_name(key, "objectEncoding") &&
        !(id == NativeObjectInput && core_name(key, "bytesAvailable")))
    {
        return FVM_NOT_FOUND;
    }
    const AmfStream *stream = static_cast<const AmfStream *>(view.resource);
    return stream ? read_byte_array(stream->bytes, key, out) :
        raise_error(view.owner, NativeIllegalOperationError, "External stream is closed", 2015);
}


/* EN/RU: See amf_contracts.hpp. / См. amf_contracts.hpp. */
FVM_Result write_amf_stream(Activation &frame, FVM_Object &view, const FVM_Value &key, const FVM_Value &value)
{
    const bool encoding = core_name(key, "objectEncoding");
    if (!encoding && !core_name(key, "endian"))
    {
        return FVM_NOT_FOUND;
    }
    AmfStream *stream = static_cast<AmfStream *>(view.resource);
    if (!stream)
    {
        return raise_error(view.owner, NativeIllegalOperationError, "External stream is closed", 2015);
    }
    if (encoding)
    {
        FVM_Value mode = value;
        const FVM_Result status = frame.coerce_operand(mode, UIntType, FVM_AVM2_NO_CLASS);
        return status != FVM_OK || mode.number == FVM_AMF_ENCODING_3 ? status :
            raise_error(view.owner, NativeArgumentError, "External stream requires AMF3", FVM_AVM2_AMF_FORMAT_ERROR);
    }
    return ByteArrayOperation(frame).write(stream->bytes, key, value);
}



/* [GC:] EN: Collect the rooted name and value args in the active output under its memory budget.
 * RU: Сохранить удерживаемые аргументы имени и значения в открытом потоке с учётом бюджета. */
FVM_Result add_amf_property(Activation &frame, FVM_Object &output, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = output.owner;
    size_t *remaining = static_cast<size_t *>(output.resource);
    if (!remaining)
    {
        return raise_error(context, NativeIllegalOperationError, "Dynamic property output is closed", 2015);
    }
    if (count != 2)
    {
        return raise_error(context, NativeArgumentError, "Expected property name and value", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_Value key = args[0];
    const FVM_Result result = frame.coerce_operand(key, StringType, FVM_AVM2_NO_CLASS, true);
    if (result != FVM_OK)
    {
        return result;
    }
    const size_t size = fvm_string_size(key);
    if (!size)
    {
        return raise_error(context, NativeArgumentError, "Empty dynamic property name", FVM_AVM2_AMF_FORMAT_ERROR);
    }
    const size_t overhead = sizeof(fvm_movieclip_storage::Properties::entry);
    if (*remaining < overhead || size > *remaining - overhead)
    {
        return FVM_OUT_OF_MEMORY;
    }
    output.properties[fvm_detail::string(key.string, size)] = args[1];
    *remaining -= overhead + size;
    fvm_value_undefined(&out);
    return FVM_OK;
}
}
