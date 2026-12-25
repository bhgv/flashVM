/* Copyright (c) 2026 bhgv
 * EN: Read the bounded ABC tables before handing anything to an AVM2 verifier.
 * RU: Читать ограниченные таблицы ABC перед передачей в верификатор AVM2.
 */
#include "abc.hpp"
#include "reader.hpp"


namespace
{


/* EN: Consume each encoded constant pool, omitting the implicit zero entry.
 * RU: Прочитать пулы констант с учётом неявной нулевой записи. */
bool pools(FVM_ABCReader &reader, FVM_ABCLayout &out)
{
    using namespace FVM_ABC;
    for (unsigned int pool = Integers; pool <= Multinames; ++pool)
    {
        unsigned long count;
        if (!reader.number(count))
        {
            return false;
        }
        out.pool[pool].offset = reader.offset();
        out.pool[pool].count = count;
        for (unsigned long i = 1; i < count; ++i)
        {
            unsigned long value;
            unsigned int kind;
            bool valid;
            switch (pool)
            {
            case Integers:
            case Unsigned:
                valid = reader.number(value, 15);
                break;
            case Doubles:
                valid = reader.skip(8);
                break;
            case Strings:
                valid = reader.number(value) && reader.skip(value);
                break;
            case Namespaces:
                valid = reader.byte(kind) && reader.numbers(1);
                break;
            case NamespaceSets:
                valid = reader.list();
                break;
            default:
                FVM_ABCName name;
                valid = fvm_abc_name(reader, name) &&
                    (name.kind != FVM_ABC_TYPE_NAME ||
                        (name.first && name.first < count && name.second < count));
                break;
            }
            if (!valid)
            {
                return false;
            }
        }
    }
    return true;
}


/* EN: Consume a method signature and its optional defaults and debug names.
 * RU: Прочитать сигнатуру метода, значения по умолчанию и имена параметров. */
bool method(FVM_ABCReader &reader, FVM_ABCMethod &out)
{
    if (!reader.number(out.parameters) || !reader.number(out.return_type))
    {
        return false;
    }
    out.parameter_types = reader.offset();
    if (!reader.numbers(out.parameters) || !reader.number(out.name) || !reader.byte(out.flags))
    {
        return false;
    }
    if ((out.flags & FVM_ABC_METHOD_ARG_LOCAL) == FVM_ABC_METHOD_ARG_LOCAL)
    {
        return false;
    }
    out.optional = 0;
    out.option_data = 0;
    if (out.flags & FVM_ABC_METHOD_OPTIONAL)
    {
        if (!reader.number(out.optional) || !out.optional || out.optional > out.parameters)
        {
            return false;
        }
        out.option_data = reader.offset();
        for (unsigned long i = 0; i < out.optional; ++i)
        {
            if (!reader.numbers(1) || !reader.skip(1))
            {
                return false;
            }
        }
    }
    return !(out.flags & FVM_ABC_METHOD_NAMES) || reader.numbers(out.parameters);
}


/* EN: Consume one trait and any trailing metadata references.
 * RU: Прочитать один член и следующие за ним ссылки метаданных. */
bool trait(FVM_ABCReader &reader, FVM_ABCTrait &out)
{
    if (!reader.number(out.name) || !reader.byte(out.flags) ||
        !reader.number(out.id) || !reader.number(out.target))
    {
        return false;
    }
    const unsigned int kind = out.flags & FVM_ABC_TRAIT_KIND_MASK;
    if (kind > FVM_ABC_TRAIT_CONST)
    {
        return false;
    }
    out.value = 0;
    out.value_kind = FVM_ABC_UNDEFINED;
    if ((kind == FVM_ABC_TRAIT_SLOT || kind == FVM_ABC_TRAIT_CONST) &&
        (!reader.number(out.value) || (out.value && !reader.byte(out.value_kind))))
    {
        return false;
    }
    return !(out.flags & FVM_ABC_TRAIT_METADATA) || reader.list();
}


/* EN: Consume the members of an owner; report its record extent on success.
 * RU: Прочитать члены владельца и при успехе вернуть их число и границу. */
bool traits(FVM_ABCReader &reader, unsigned long *seen = 0, size_t *offset = 0)
{
    unsigned long count;
    if (!reader.number(count))
    {
        return false;
    }
    if (offset)
    {
        *offset = reader.offset();
    }
    for (unsigned long i = 0; i < count; ++i)
    {
        FVM_ABCTrait ignored;
        if (!trait(reader, ignored))
        {
            return false;
        }
    }
    if (seen)
    {
        *seen = count;
    }
    return true;
}


/* EN: Read an instance record, consuming the interface list and member traits.
 * RU: Прочитать запись экземпляра, пропустив список интерфейсов и члены. */
bool instance(FVM_ABCReader &reader, FVM_ABCInstance &out)
{
    out.protected_ns = 0;
    if (!reader.number(out.name) || !reader.number(out.base) || !reader.byte(out.flags) ||
        ((out.flags & FVM_ABC_INSTANCE_PROTECTED) && !reader.number(out.protected_ns)) ||
        !reader.number(out.interfaces))
    {
        return false;
    }
    out.interface_names = reader.offset();
    return reader.numbers(out.interfaces) && reader.number(out.initializer) &&
        traits(reader, &out.trait_count, &out.traits);
}


/* EN: Consume signatures, metadata and paired class declaration tables.
 * RU: Прочитать сигнатуры, метаданные и парные таблицы объявлений классов. */
bool declarations(FVM_ABCReader &reader, FVM_ABCLayout &out)
{
    unsigned long metadata;
    if (!reader.number(out.method_count))
    {
        return false;
    }
    out.methods = reader.offset();
    for (unsigned long i = 0; i < out.method_count; ++i)
    {
        FVM_ABCMethod record;
        if (!method(reader, record))
        {
            return false;
        }
    }
    if (!reader.number(metadata))
    {
        return false;
    }
    for (unsigned long i = 0; i < metadata; ++i)
    {
        unsigned long entries;
        if (!reader.numbers(1) || !reader.number(entries) || !reader.numbers(entries * 2))
        {
            return false;
        }
    }
    if (!reader.number(out.class_count))
    {
        return false;
    }
    out.instances = reader.offset();
    for (unsigned long i = 0; i < out.class_count; ++i)
    {
        FVM_ABCInstance record;
        if (!instance(reader, record) || record.initializer >= out.method_count)
        {
            return false;
        }
    }
    out.classes = reader.offset();
    for (unsigned long i = 0; i < out.class_count; ++i)
    {
        unsigned long initializer;
        if (!reader.number(initializer) || initializer >= out.method_count || !traits(reader))
        {
            return false;
        }
    }
    return true;
}


/* EN: Read a script entry point and consume the script traits.
 * RU: Прочитать точку входа скрипта и пропустить его члены. */
bool script(FVM_ABCReader &reader, unsigned long methods, unsigned long &initializer, unsigned long *trait_count = 0,
            size_t *trait_offset = 0)
{
    return reader.number(initializer) && initializer < methods && traits(reader, trait_count, trait_offset);
}


/* EN: Consume a body and bound its exception ranges and borrowed code.
 * RU: Прочитать тело метода и проверить границы кода и исключений. */
bool body(FVM_ABCReader &reader, const unsigned char *data, unsigned long methods, FVM_ABCBody &out)
{
    if (!reader.number(out.method) || out.method >= methods || !reader.number(out.max_stack) ||
        !reader.number(out.local_count) || !reader.number(out.initial_scope) ||
        !reader.number(out.max_scope) || out.initial_scope > out.max_scope || !reader.number(out.code_size))
    {
        return false;
    }
    out.code = data + reader.offset();
    if (!reader.skip(out.code_size) || !reader.number(out.exception_count))
    {
        return false;
    }
    out.exceptions = reader.offset();
    for (unsigned long i = 0; i < out.exception_count; ++i)
    {
        unsigned long from, to, target;
        if (!reader.number(from) || !reader.number(to) || !reader.number(target) ||
            from >= to || to > out.code_size || target >= out.code_size || !reader.numbers(2))
        {
            return false;
        }
    }
    return traits(reader, &out.trait_count, &out.traits);
}
}


/* EN/RU: See abc.hpp. / См. abc.hpp. */
FVM_Result fvm_abc_read(const unsigned char *data, size_t size, FVM_ABCLayout &layout)
{
    if (!data || size < 4)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (data[0] != 16 || data[1] != 0 || data[2] != 46 || data[3] != 0)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_ABCReader reader(data, size);
    FVM_ABCLayout result;
    if (!pools(reader, result) || !declarations(reader, result) || !reader.number(result.script_count))
    {
        return FVM_INVALID_ARGUMENT;
    }
    result.scripts = reader.offset();
    for (unsigned long i = 0; i < result.script_count; ++i)
    {
        unsigned long entry;
        if (!script(reader, result.method_count, entry))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    if (!reader.number(result.body_count) || result.body_count > result.method_count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result.bodies = reader.offset();
    for (unsigned long i = 0; i < result.body_count; ++i)
    {
        FVM_ABCBody record;
        if (!body(reader, data, result.method_count, record))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    if (reader.offset() != size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    layout = result;
    return FVM_OK;
}


/* EN/RU: See abc.hpp. / См. abc.hpp. */
FVM_Result fvm_abc_read_instance(const unsigned char *data, size_t size, size_t &offset, FVM_ABCInstance &out)
{
    if (!data || offset < 4 || offset >= size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ABCReader reader(data, size, offset);
    FVM_ABCInstance record;
    if (!instance(reader, record))
    {
        return FVM_INVALID_ARGUMENT;
    }
    out = record;
    offset = reader.offset();
    return FVM_OK;
}


/* EN/RU: See abc.hpp. / См. abc.hpp. */
FVM_Result fvm_abc_read_class(const unsigned char *data, size_t size, size_t &offset, FVM_ABCClass &out)
{
    if (!data || offset < 4 || offset >= size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ABCReader reader(data, size, offset);
    FVM_ABCClass record;
    if (!reader.number(record.initializer) || !traits(reader, &record.trait_count, &record.traits))
    {
        return FVM_INVALID_ARGUMENT;
    }
    out = record;
    offset = reader.offset();
    return FVM_OK;
}


/* EN/RU: See abc.hpp. / См. abc.hpp. */
FVM_Result fvm_abc_read_script(const unsigned char *data, size_t size, unsigned long methods,
                              size_t &offset, unsigned long &initializer, unsigned long *trait_count,
                              size_t *trait_offset)
{
    if (!data || offset < 4 || offset >= size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ABCReader reader(data, size, offset);
    unsigned long entry, count;
    size_t first_trait;
    if (!script(reader, methods, entry, &count, &first_trait))
    {
        return FVM_INVALID_ARGUMENT;
    }
    offset = reader.offset();
    initializer = entry;
    if (trait_count)
    {
        *trait_count = count;
    }
    if (trait_offset)
    {
        *trait_offset = first_trait;
    }
    return FVM_OK;
}


/* EN/RU: See abc.hpp. / См. abc.hpp. */
FVM_Result fvm_abc_read_body(const unsigned char *data, size_t size, unsigned long methods,
                            size_t &offset, FVM_ABCBody &out)
{
    if (!data || offset < 4 || offset >= size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ABCReader reader(data, size, offset);
    FVM_ABCBody record;
    if (!body(reader, data, methods, record))
    {
        return FVM_INVALID_ARGUMENT;
    }
    offset = reader.offset();
    out = record;
    return FVM_OK;
}


/* EN/RU: See abc.hpp. / См. abc.hpp. */
FVM_Result fvm_abc_read_method(const unsigned char *data, size_t size, size_t &offset, FVM_ABCMethod &out)
{
    if (!data || offset < 4 || offset >= size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ABCReader reader(data, size, offset);
    FVM_ABCMethod record;
    if (!method(reader, record))
    {
        return FVM_INVALID_ARGUMENT;
    }
    offset = reader.offset();
    out = record;
    return FVM_OK;
}


/* EN/RU: See abc.hpp. / См. abc.hpp. */
FVM_Result fvm_abc_read_trait(const unsigned char *data, size_t size, size_t &offset, FVM_ABCTrait &out)
{
    if (!data || offset < 4 || offset >= size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ABCReader reader(data, size, offset);
    FVM_ABCTrait record;
    if (!trait(reader, record))
    {
        return FVM_INVALID_ARGUMENT;
    }
    offset = reader.offset();
    out = record;
    return FVM_OK;
}


/* EN/RU: See abc.hpp. / См. abc.hpp. */
bool fvm_abc_accepts_arguments(const FVM_ABCMethod &signature, size_t count)
{
    return count >= signature.parameters - signature.optional &&
        (count <= signature.parameters || (signature.flags & FVM_ABC_METHOD_ARG_LOCAL));
}
