/* Copyright (c) 2026 bhgv
 * EN: Resolve static ABC names and recognize public runtime member keys.
 * RU: Разрешать статические имена ABC и распознавать публичные динамические ключи.
 */
#include "names.hpp"
#include "builtin_names.hpp"
#include "abc.hpp"
#include "reader.hpp"
#include "../details/hash_table.hpp"
#include <cstring>

namespace fvm_avm2
{
namespace
{

/* EN: Exact counted string key for a namespace URI.
 * RU: Строковый ключ URI пространства имён с учётом длины. */
struct NamespaceKey
{
    unsigned int kind;      /* Namespace discriminator after public normalization. */
    const char *uri;        /* Borrowed URI bytes. */
    size_t size;            /* Byte length. */


    /* EN: Compare namespace identities by kind and full URI.
     * RU: Сравнить пространства имён по виду и полному URI. */
    bool operator==(const NamespaceKey &other) const
    {
        return kind == other.kind && size == other.size && (!size || std::memcmp(uri, other.uri, size) == 0);
    }
};


/* EN: Hash the namespace discriminator and counted URI, including NUL.
 * RU: Хешировать вид пространства и URI, включая нулевые байты. */
unsigned long hash_key(const NamespaceKey &key)
{
    unsigned long hash = fvm_detail::hash_key((unsigned long)key.kind);
    for (size_t i = 0; i < key.size; ++i)
    {
        hash = (hash ^ (unsigned char)key.uri[i]) * 16777619UL;
    }
    return hash;
}


/* EN: Charge count entries of width to limit before owning their storage.
 * RU: Списать count записей ширины width из limit до выделения. */
bool charge(size_t &limit, unsigned long count, size_t width)
{
    if (count > limit / width)
    {
        return false;
    }
    limit -= (size_t)count * width;
    return true;
}


/* EN: Decode the namespace pool and canonicalize non-private duplicate URIs.
 * RU: Прочитать пул пространств и объединить одинаковые незакрытые URI. */
FVM_Result namespaces(const unsigned char *data, size_t size, const FVM_ABCPool &pool,
    const fvm_detail::vector<FVM_Value> &strings, Names &out)
{
    out.spaces.resize(pool.count);
    FVM_ABCReader reader(data, size, pool.offset);
    typedef fvm_detail::map<NamespaceKey, size_t> NamespaceMap;
    NamespaceMap index;
    for (unsigned long i = 1; i < pool.count; ++i)
    {
        unsigned int kind;
        unsigned long uri;
        if (!reader.byte(kind) || !reader.number(uri) || (uri && uri >= strings.size()))
        {
            return FVM_INVALID_ARGUMENT;
        }
        switch (kind)
        {
        case FVM_ABC_NAMESPACE:
        case FVM_ABC_PACKAGE_NS:
        case FVM_ABC_PACKAGE_INTERNAL:
        case FVM_ABC_PROTECTED_NS:
        case FVM_ABC_EXPLICIT_NS:
        case FVM_ABC_STATIC_PROTECTED_NS:
        case FVM_ABC_PRIVATE_NS:
            break;
        default:
            return FVM_INVALID_ARGUMENT;
        }
        Namespace &entry = out.spaces[i];
        const size_t length = uri ? fvm_value_string_size(&strings[uri]) : 0;
        entry.identity = i;
        entry.package = 0;
        entry.id = 0;
        entry.uri = uri;
        entry.kind = kind;
        entry.packages = uri ? package_flags(kind, strings[uri]) :
            (kind == FVM_ABC_NAMESPACE || kind == FVM_ABC_PACKAGE_NS ? PublicPackage : 0U);
        if (kind != FVM_ABC_PRIVATE_NS)
        {
            const NamespaceKey key = {(entry.packages & PublicPackage) ? FVM_ABC_PACKAGE_NS : kind,
                                      uri ? strings[uri].string : "", length};
            NamespaceMap::const_iterator prior = index.find(key);
            if (prior != index.end())
            {
                entry.identity = prior->second;
            }
            else
            {
                index[key] = i;
            }
        }
    }
    return FVM_OK;
}


/* EN: Decode namespace sets with checked indices and one shared backing array.
 * RU: Прочитать наборы пространств с проверкой индексов и общим массивом записей. */
FVM_Result namespace_sets(const unsigned char *data, size_t size, const FVM_ABCPool &pool,
                          size_t &limit, Names &out)
{
    out.sets.resize(pool.count);
    FVM_ABCReader reader(data, size, pool.offset);
    for (unsigned long i = 1; i < pool.count; ++i)
    {
        unsigned long count;
        if (!reader.number(count))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (!charge(limit, count, sizeof(size_t)))
        {
            return FVM_OUT_OF_MEMORY;
        }
        NamespaceSet range = {out.namespace_members.size(), 0, false};
        for (unsigned long j = 0; j < count; ++j)
        {
            unsigned long ns;
            if (!reader.number(ns) || (ns && ns >= out.spaces.size()))
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (ns)
            {
                out.namespace_members.push_back(out.spaces[ns].identity);
                ++range.count;
            }
            else
            {
                range.any_namespace = true;
            }
        }
        out.sets[i] = range;
    }
    return FVM_OK;
}


/* EN: Load the static portions of name records and classify their namespace masks.
 * RU: Прочитать статические поля имён и распознать их пространства. */
FVM_Result multinames(const unsigned char *data, size_t size, const FVM_ABCPool &pool,
                       const fvm_detail::vector<FVM_Value> &strings, Names &out, size_t limit)
{
    out.values.resize(pool.count);
    fvm_detail::vector<unsigned int> set_kinds(out.sets.size());
    for (size_t i = 1; i < out.sets.size(); ++i)
    {
        const NamespaceSet &set = out.sets[i];
        for (size_t j = 0; j < set.count; ++j)
        {
            const Namespace &entry = out.spaces[out.namespace_members[set.first + j]];
            set_kinds[i] |= entry.packages;
        }
    }
    FVM_ABCReader reader(data, size, pool.offset);
    for (unsigned long i = 1; i < pool.count; ++i)
    {
        FVM_ABCName raw;
        if (!fvm_abc_name(reader, raw))
        {
            return FVM_INVALID_ARGUMENT;
        }
        Name &name = out.values[i];
        unsigned int packages;
        if (raw.kind == FVM_ABC_TYPE_NAME)
        {
            if (!raw.first || raw.first >= pool.count || raw.second >= pool.count)
            {
                return FVM_INVALID_ARGUMENT;
            }
            name.generic_base = raw.first;
            name.generic_argument = raw.second;
            continue;
        }
        else if (raw.kind == FVM_ABC_QNAME || raw.kind == FVM_ABC_QNAME_A)
        {
            if (raw.first && raw.first >= out.spaces.size())
            {
                return FVM_INVALID_ARGUMENT;
            }
            name.qualified = raw.first != 0;
            name.xml_any_namespace = !name.qualified;
            name.space = raw.first ? out.spaces[raw.first].identity : 0;
            name.text = raw.second;
            packages = raw.first ? out.spaces[raw.first].packages : 0;
        }
        else if (raw.kind == FVM_ABC_MULTINAME || raw.kind == FVM_ABC_MULTINAME_A)
        {
            if (!raw.second || raw.second >= out.sets.size())
            {
                return FVM_INVALID_ARGUMENT;
            }
            name.space = raw.second;
            name.text = raw.first;
            name.xml_any_namespace = out.sets[raw.second].any_namespace;
            packages = set_kinds[raw.second];
        }
        else if (raw.kind == FVM_ABC_MULTINAME_L || raw.kind == FVM_ABC_MULTINAME_LA)
        {
            if (!raw.first || raw.first >= out.sets.size())
            {
                return FVM_INVALID_ARGUMENT;
            }
            name.space = raw.first;
            name.late_member = true;
            name.xml_any_namespace = out.sets[raw.first].any_namespace;
            name.public_member = !name.xml_any_namespace && (set_kinds[raw.first] & PublicPackage) != 0;
            name.xml_attribute = raw.kind == FVM_ABC_MULTINAME_LA;
            continue;
        }
        else if (raw.kind == FVM_ABC_RTQNAME || raw.kind == FVM_ABC_RTQNAME_A ||
                 raw.kind == FVM_ABC_RTQNAME_L || raw.kind == FVM_ABC_RTQNAME_LA)
        {
            if (raw.first && raw.first >= strings.size())
            {
                return FVM_INVALID_ARGUMENT;
            }
            name.text = raw.first;
            name.late_namespace = true;
            name.late_member = raw.kind == FVM_ABC_RTQNAME_L || raw.kind == FVM_ABC_RTQNAME_LA;
            name.xml_attribute = raw.kind == FVM_ABC_RTQNAME_A || raw.kind == FVM_ABC_RTQNAME_LA;
            continue;
        }
        else
        {
            continue;
        }
        if (name.text && name.text >= strings.size())
        {
            return FVM_INVALID_ARGUMENT;
        }
        name.public_member = (packages & PublicPackage) != 0;
        name.as3_member = (packages & AS3Package) != 0;
        name.byte_array_member = (packages & ByteArrayInterface) != 0;
        name.dispatcher_member = (packages & DispatcherInterface) != 0;
        name.xml_attribute = raw.kind == FVM_ABC_QNAME_A || raw.kind == FVM_ABC_MULTINAME_A;
        name.xml_wildcard = !name.text;
        if (name.xml_attribute)
        {
            name.attribute_text = name.text;
            name.text = 0;
        }
        if (name.text)
        {
            const FVM_Value &text = strings[name.text];
            const size_t length = fvm_value_string_size(&text);
            if (length > limit)
            {
                return FVM_OUT_OF_MEMORY;
            }
            limit -= length;
            builtins(text, packages, name);
        }
    }
    return FVM_OK;
}
}


/* EN/RU: See names.hpp. / См. names.hpp. */
FVM_Result read_names(const unsigned char *data, size_t size, const FVM_ABCLayout &layout,
                       const fvm_detail::vector<FVM_Value> &strings, size_t &limit, Names &out)
{
    const FVM_ABCPool &ns = layout.pool[FVM_ABC::Namespaces];
    const FVM_ABCPool &sets = layout.pool[FVM_ABC::NamespaceSets];
    const FVM_ABCPool &names = layout.pool[FVM_ABC::Multinames];
    if (!charge(limit, ns.count, sizeof(Namespace) + sizeof(fvm_detail::map<NamespaceKey, size_t>::entry)) ||
        !charge(limit, sets.count, sizeof(NamespaceSet) + sizeof(unsigned char)) ||
        !charge(limit, names.count, sizeof(Name)))
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_Result result = namespaces(data, size, ns, strings, out);
    if (result == FVM_OK)
    {
        result = namespace_sets(data, size, sets, limit, out);
    }
    if (result == FVM_OK)
    {
        result = multinames(data, size, names, strings, out, limit);
    }
    if (result == FVM_OK)
    {
        result = validate_generic_names(out, limit);
    }
    return result;
}


/* EN/RU: See names.hpp. / См. names.hpp. */
FVM_Result type_at(const Names &names, unsigned long index, Type &out)
{
    if (!index)
    {
        out = AnyType;
        return FVM_OK;
    }
    if (index >= names.values.size())
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!names.values[index].builtin_type)
    {
        return FVM_UNSUPPORTED;
    }
    out = names.values[index].type;
    return FVM_OK;
}
}
