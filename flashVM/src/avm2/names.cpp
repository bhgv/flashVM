/* Copyright (c) 2026 bhgv
 * EN: Resolve static ABC names and recognize public runtime member keys.
 * RU: Разрешать статические имена ABC и распознавать публичные динамические ключи.
 */
#include "names.hpp"
#include "host_bindings.hpp"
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


/* EN: Compare text with a terminated identifier of a known length.
 * RU: Сравнить text с идентификатором name известной длины. */
bool matches(const FVM_Value &text, const char *name, size_t size)
{
    return fvm_value_string_size(&text) == size && std::memcmp(text.string, name, size) == 0;
}

enum PackageFlag
{
    PublicPackage = 1U,    /* Empty public namespace. */
    ExtensionPackage = 2U, /* flashvm. */
    DisplayPackage = 4U,   /* flash.display. */
    EventsPackage = 8U,    /* flash.events. */
    NetPackage = 16U,      /* flash.net. */
    ErrorsPackage = 32U,   /* flash.errors. */
    AS3Package = 64U,      /* Exact AS3 builtin namespace URI. */
    UtilsPackage = 128U,    /* flash.utils. */
    ByteArrayInterface = 256U /* flash.utils:IDataInput or flash.utils:IDataOutput. */
};

/* EN: Classify namespace kind and URI for the exact built-in packages.
 * RU: Сопоставить тип и URI пространства с поддерживаемыми пакетами. */
unsigned int package_flags(unsigned int kind, const FVM_Value &uri)
{
    if (!fvm_value_string_size(&uri) && (kind == FVM_ABC_NAMESPACE || kind == FVM_ABC_PACKAGE_NS))
    {
        return PublicPackage;
    }
    if ((kind == FVM_ABC_NAMESPACE || kind == FVM_ABC_PACKAGE_NS) &&
        matches(uri, "http://adobe.com/AS3/2006/builtin", sizeof("http://adobe.com/AS3/2006/builtin") - 1))
    {
        return AS3Package;
    }
    if (kind == FVM_ABC_NAMESPACE &&
        (matches(uri, "flash.utils:IDataInput", sizeof("flash.utils:IDataInput") - 1) ||
         matches(uri, "flash.utils:IDataOutput", sizeof("flash.utils:IDataOutput") - 1)))
    {
        return ByteArrayInterface;
    }
    if (kind == FVM_ABC_PACKAGE_NS)
    {
        if (matches(uri, "flashvm", sizeof("flashvm") - 1))
        {
            return ExtensionPackage;
        }
        if (matches(uri, "flash.display", sizeof("flash.display") - 1))
        {
            return DisplayPackage;
        }
        if (matches(uri, "flash.events", sizeof("flash.events") - 1))
        {
            return EventsPackage;
        }
        if (matches(uri, "flash.errors", sizeof("flash.errors") - 1))
        {
            return ErrorsPackage;
        }
        if (matches(uri, "flash.net", sizeof("flash.net") - 1))
        {
            return NetPackage;
        }
        if (matches(uri, "flash.utils", sizeof("flash.utils") - 1))
        {
            return UtilsPackage;
        }
    }
    return 0;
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
        const NamespaceSet range = {out.namespace_members.size(), (size_t)count};
        for (unsigned long j = 0; j < count; ++j)
        {
            unsigned long ns;
            if (!reader.number(ns) || !ns || ns >= out.spaces.size())
            {
                return FVM_INVALID_ARGUMENT;
            }
            out.namespace_members.push_back(out.spaces[ns].identity);
        }
        out.sets[i] = range;
    }
    return FVM_OK;
}


/* EN: Determine the host and type spellings for a static local name.
 * RU: Распознать поддерживаемые имена типов и нативных функций. */
void builtins(const FVM_Value &text, unsigned int packages, Name &out)
{
    if (packages & (PublicPackage | ErrorsPackage))
    {
        GlobalNative error = out.public_member ? error_class(text, false) : NoNative;
        if (error == NoNative && (packages & ErrorsPackage))
        {
            error = error_class(text, true);
        }
        if (error != NoNative)
        {
            out.type = error_type(error);
            out.native = error;
            out.builtin_type = true;
            return;
        }
    }
    if (out.public_member)
    {
        struct TypeName
        {
            const char *name; /* Empty-public spelling. */
            Type type;       /* Matching scalar type. */
            GlobalNative id; /* Global token when exposed at runtime. */
        };
        const TypeName types[] = {
            {"void", VoidType, NoNative}, {"Boolean", BooleanType, NativeBoolean},
            {"Number", NumberType, NativeNumber}, {"int", IntType, NativeInt},
            {"uint", UIntType, NativeUInt}, {"String", StringType, NativeString},
            {"Object", ObjectType, NativeObject}, {"Function", FunctionType, NativeFunction},
            {"Array", ArrayType, NativeArray}, {"RegExp", RegExpType, NativeRegExp}, {"Date", DateType, NativeDate}
        };
        for (size_t i = 0; i < sizeof(types) / sizeof(types[0]); ++i)
        {
            if (matches(text, types[i].name, std::strlen(types[i].name)))
            {
                out.type = types[i].type;
                out.native = types[i].id;
                out.builtin_type = true;
                break;
            }
        }
        if (matches(text, "trace", 5))
        {
            out.native = NativeTrace;
        }
        else if (matches(text, "undefined", sizeof("undefined") - 1))
        {
            out.native = NativeUndefined;
        }
        else if (matches(text, "NaN", sizeof("NaN") - 1))
        {
            out.native = NativeNaN;
        }
        else if (matches(text, "Infinity", sizeof("Infinity") - 1))
        {
            out.native = NativeInfinity;
        }
        else if (matches(text, "Math", sizeof("Math") - 1))
        {
            out.native = NativeMath;
        }
    }
    struct ClassName
    {
        unsigned int package; /* Approved namespace mask. */
        const char *text;     /* Exact counted class spelling. */
        GlobalNative native;  /* Runtime class identity. */
        Type type;           /* Reference coercion, or AnyType for an unimplemented type. */
    };
    const ClassName classes[] = {
        {UtilsPackage, "ByteArray", NativeByteArray, ByteArrayType},
        {UtilsPackage, "Endian", NativeEndian, AnyType},
        {UtilsPackage, "IDataInput", NativeDataInput, DataInputType},
        {UtilsPackage, "IDataOutput", NativeDataOutput, DataOutputType},
        {EventsPackage, "EventDispatcher", NativeEventDispatcher, AnyType},
        {DisplayPackage, "DisplayObject", NativeDisplayObject, DisplayObjectType},
        {DisplayPackage, "InteractiveObject", NativeInteractiveObject, AnyType},
        {DisplayPackage, "DisplayObjectContainer", NativeDisplayContainer, DisplayContainerType},
        {DisplayPackage, "Shape", NativeShape, ShapeType},
        {DisplayPackage, "Graphics", NativeGraphics, GraphicsType},
        {DisplayPackage, "Sprite", NativeSprite, SpriteType},
        {DisplayPackage, "MovieClip", NativeMovieClip, MovieClipType},
        {DisplayPackage, "Loader", NativeLoader, LoaderType},
        {DisplayPackage, "LoaderInfo", NativeLoaderInfo, LoaderInfoType},
        {NetPackage, "URLRequest", NativeURLRequest, URLRequestType},
        {NetPackage, "ObjectEncoding", NativeObjectEncoding, AnyType},
        {EventsPackage, "Event", NativeEvent, EventType},
        {EventsPackage, "IOErrorEvent", NativeIOErrorEvent, IOErrorEventType},
        {EventsPackage, "ProgressEvent", NativeProgressEvent, ProgressEventType}
    };
    for (size_t i = 0; i < sizeof(classes) / sizeof(classes[0]); ++i)
    {
        const ClassName &klass = classes[i];
        if ((packages & klass.package) && matches(text, klass.text, std::strlen(klass.text)))
        {
            out.native = klass.native;
            out.type = klass.type;
            out.builtin_type = klass.type != AnyType;
            return;
        }
    }
    if (!(packages & ExtensionPackage))
    {
        return;
    }
    if (matches(text, "Channel", 7))
    {
        out.native = NativeChannel;
        out.type = ChannelType;
    }
    else if (matches(text, "Mutex", 5))
    {
        out.native = NativeMutex;
        out.type = MutexType;
    }
    else if (matches(text, "Table", 5))
    {
        out.native = NativeTable;
        out.type = TableType;
    }
    else if (matches(text, "Async", 5))
    {
        out.native = NativeAsync;
    }
    else if (matches(text, "Task", 4))
    {
        out.type = TaskType;
    }
    else if (matches(text, "TaskResult", 10))
    {
        out.type = TaskResultType;
    }
    else if (matches(text, "Ref", 3))
    {
        out.native = NativeRef;
        out.type = RefType;
    }
    out.builtin_type = out.type != AnyType;
}


/* EN: Load the static portions of name records and classify their namespace masks.
 * RU: Прочитать статические поля имён и распознать их пространства. */
FVM_Result multinames(const unsigned char *data, size_t size, const FVM_ABCPool &pool,
                       const fvm_detail::vector<FVM_Value> &strings, Names &out, size_t limit)
{
    out.values.resize(pool.count);
    fvm_detail::vector<unsigned char> set_kinds(out.sets.size());
    for (size_t i = 1; i < out.sets.size(); ++i)
    {
        const NamespaceSet &set = out.sets[i];
        for (size_t j = 0; j < set.count; ++j)
        {
            const Namespace &entry = out.spaces[out.namespace_members[set.first + j]];
            set_kinds[i] |= static_cast<unsigned char>(entry.packages);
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
        if (raw.kind == FVM_ABC_QNAME || raw.kind == FVM_ABC_QNAME_A)
        {
            if (!raw.first || raw.first >= out.spaces.size())
            {
                return FVM_INVALID_ARGUMENT;
            }
            name.qualified = true;
            name.space = out.spaces[raw.first].identity;
            name.text = raw.second;
            packages = out.spaces[raw.first].packages;
        }
        else if (raw.kind == FVM_ABC_MULTINAME || raw.kind == FVM_ABC_MULTINAME_A)
        {
            if (!raw.second || raw.second >= out.sets.size())
            {
                return FVM_INVALID_ARGUMENT;
            }
            name.space = raw.second;
            name.text = raw.first;
            packages = set_kinds[raw.second];
        }
        else if (raw.kind == FVM_ABC_MULTINAME_L)
        {
            if (!raw.first || raw.first >= out.sets.size())
            {
                return FVM_INVALID_ARGUMENT;
            }
            name.late_member = (set_kinds[raw.first] & PublicPackage) != 0;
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
        if (raw.kind == FVM_ABC_QNAME_A || raw.kind == FVM_ABC_MULTINAME_A)
        {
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
