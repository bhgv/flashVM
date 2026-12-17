/* Copyright (c) 2026 bhgv
 * EN: List public class-side and instance-side Player 9 ABC traits for the SDK matrix.
 * RU: Перечислять открытые члены классов и экземпляров ABC для матрицы SDK Player 9.
 */
#include "../../src/avm2/abc.hpp"
#include "../../src/avm2/reader.hpp"
#include "player9_literal_init.hpp"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>


namespace
{

/* EN: Own decoded namespace identity and URI index from a verified constant pool.
 * RU: Хранить вид пространства имён и индекс URI из проверенного пула. */
struct Space
{
    unsigned int kind; /* ABC namespace discriminator. */
    unsigned long uri; /* Counted string pool index. */
};


/* EN: Own one ABC image and the indices needed to print qualified names.
 * RU: Владеть одним образом ABC и индексами для вывода полных имён. */
struct Catalogue
{
    std::vector<unsigned char> bytes; /* Owned source image. */
    FVM_ABCLayout layout;            /* Checked table offsets in bytes. */
    std::vector<std::string> strings; /* Byte-exact namespace and trait spellings. */
    std::vector<Space> spaces;        /* Indexed by the namespace operand. */
    std::vector<FVM_ABCName> names;   /* Indexed by the multiname operand. */
    fvm_avm2::Constants constants;    /* Scalar pools used only in literal mode. */
    std::vector<FVM_ABCBody> bodies;   /* Optional method bodies borrowing bytes. */
};

const char As3Namespace[] = "http://adobe.com/AS3/2006/builtin"; /* Built-in ActionScript namespace. */


/* EN: Decode the pools of catalogue from the already verified image.
 * RU: Прочитать пулы catalogue из предварительно проверенного образа. */
bool load_names(Catalogue &catalogue)
{
    const unsigned char *data = &catalogue.bytes[0];
    const size_t size = catalogue.bytes.size();
    const FVM_ABCPool &text = catalogue.layout.pool[FVM_ABC::Strings];
    const FVM_ABCPool &space = catalogue.layout.pool[FVM_ABC::Namespaces];
    const FVM_ABCPool &names = catalogue.layout.pool[FVM_ABC::Multinames];
    catalogue.strings.resize(text.count ? text.count : 1);
    catalogue.spaces.resize(space.count);
    catalogue.names.resize(names.count);
    FVM_ABCReader strings(data, size, text.offset);
    for (unsigned long i = 1; i < text.count; ++i)
    {
        unsigned long length;
        if (!strings.number(length) || length > strings.remaining())
        {
            return false;
        }
        catalogue.strings[i].assign(reinterpret_cast<const char *>(data + strings.offset()), length);
        strings.skip(length);
    }
    FVM_ABCReader spaces(data, size, space.offset);
    for (unsigned long i = 1; i < space.count; ++i)
    {
        Space &item = catalogue.spaces[i];
        if (!spaces.byte(item.kind) || !spaces.number(item.uri) || item.uri >= catalogue.strings.size())
        {
            return false;
        }
    }
    FVM_ABCReader multinames(data, size, names.offset);
    for (unsigned long i = 1; i < names.count; ++i)
    {
        if (!fvm_abc_name(multinames, catalogue.names[i]))
        {
            return false;
        }
    }
    return true;
}


/* EN: Resolve a declared QName from the same catalogue, or return null on invalid indices.
 * RU: Разрешить объявленный QName из catalogue или вернуть null при неверных индексах. */
const Space *qname(const Catalogue &catalogue, unsigned long index, std::string &name)
{
    if (!index || index >= catalogue.names.size())
    {
        return 0;
    }
    const FVM_ABCName &item = catalogue.names[index];
    if (item.kind != FVM_ABC_QNAME || !item.first || item.first >= catalogue.spaces.size() ||
        !item.second || item.second >= catalogue.strings.size())
    {
        return 0;
    }
    name = catalogue.strings[item.second];
    return &catalogue.spaces[item.first];
}


/* EN: Read literal pools and locate each verified body by method index.
 * RU: Прочитать пулы литералов и найти каждое проверенное тело по индексу метода. */
bool load_literals(Catalogue &catalogue)
{
    const unsigned char *data = &catalogue.bytes[0];
    const size_t size = catalogue.bytes.size();
    size_t limit = 64U * 1024U * 1024U;
    if (fvm_avm2::read_constants(data, size, catalogue.layout, limit, catalogue.constants) != FVM_OK)
    {
        return false;
    }
    catalogue.bodies.resize(catalogue.layout.method_count);
    size_t offset = catalogue.layout.bodies;
    for (unsigned long i = 0; i < catalogue.layout.body_count; ++i)
    {
        FVM_ABCBody body;
        if (fvm_abc_read_body(data, size, catalogue.layout.method_count, offset, body) != FVM_OK ||
            catalogue.bodies[body.method].code)
        {
            return false;
        }
        catalogue.bodies[body.method] = body;
    }
    return true;
}


/* EN: Append a scalar oracle without TSV delimiters in a counted UTF-8 string.
 * RU: Дописать скалярный эталон без разделителей TSV в строке UTF-8 с известной длиной. */
void print_literal(const FVM_Value &value)
{
    switch (value.type)
    {
    case FVM_VALUE_STRING:
    {
        std::fputs("\tstring\t", stdout);
        const size_t count = fvm_value_string_size(&value);
        for (size_t i = 0; i < count; ++i)
        {
            std::printf("%02x", static_cast<unsigned int>(static_cast<unsigned char>(value.string[i])));
        }
        break;
    }
    case FVM_VALUE_NUMBER:
        std::printf("\tnumber\t%.17g", value.number);
        break;
    case FVM_VALUE_BOOLEAN:
        std::printf("\tboolean\t%s", value.boolean ? "true" : "false");
        break;
    case FVM_VALUE_NULL:
        std::fputs("\tnull\tnull", stdout);
        break;
    default:
        break;
    }
}


/* EN: Read the const's literal assignment or explicit pool default, if available.
 * RU: Прочитать литеральное присваивание const или явное значение из пула при наличии. */
void print_const(const Catalogue &catalogue, const FVM_ABCTrait &trait, const player9::Literals *initialized)
{
    if (!initialized)
    {
        return;
    }
    const player9::Literals::const_iterator value = initialized->find(trait.name);
    if (value != initialized->end())
    {
        print_literal(value->second);
    }
    else if (trait.value)
    {
        FVM_Value literal;
        bool namespace_literal;
        if (fvm_avm2::constant_value(catalogue.constants, trait.value_kind, trait.value, literal,
                                    namespace_literal) == FVM_OK && !namespace_literal)
        {
            print_literal(literal);
        }
    }
}


/* EN: Print count accessible declarations of owner from one class side.
 * RU: Вывести доступные объявления owner из count записей одной стороны класса. */
bool print_traits(const Catalogue &catalogue, const std::string &owner, const std::string &interface_uri,
                  const char *side, unsigned long count, size_t offset, const player9::Literals *initialized)
{
    static const char *const kinds[] = {
        "slot", "method", "get", "set", "class", "function", "const"
    }; /* Indexed by the verified ABC trait kind. */
    for (unsigned long i = 0; i < count; ++i)
    {
        FVM_ABCTrait trait;
        if (fvm_abc_read_trait(&catalogue.bytes[0], catalogue.bytes.size(), offset, trait) != FVM_OK)
        {
            return false;
        }
        std::string name;
        const Space *space = qname(catalogue, trait.name, name);
        if (!space)
        {
            return false;
        }
        const std::string &uri = catalogue.strings[space->uri];
        const unsigned int kind = trait.flags & FVM_ABC_TRAIT_KIND_MASK;
        const bool accessible = space->kind == FVM_ABC_PACKAGE_NS ||
            (space->kind == FVM_ABC_NAMESPACE && (uri.empty() || uri == As3Namespace || uri == interface_uri));
        if (accessible)
        {
            std::printf("%s\t%s\t%s\t%s\t%s", owner.c_str(), side, kinds[kind], name.c_str(), uri.c_str());
            if (kind == FVM_ABC_TRAIT_CONST && uri.empty())
            {
                print_const(catalogue, trait, initialized);
            }
            std::fputc('\n', stdout);
        }
    }
    return true;
}


/* EN: Read one ABC at path and list its declared public members and constructors.
 * RU: Прочитать ABC из path и перечислить открытые члены и конструкторы. */
bool inspect(const char *path, bool literals)
{
    std::ifstream input(path, std::ios::binary);
    Catalogue catalogue;
    catalogue.bytes.assign(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
    if (catalogue.bytes.empty() ||
        fvm_abc_read(&catalogue.bytes[0], catalogue.bytes.size(), catalogue.layout) != FVM_OK ||
        !load_names(catalogue) || (literals && !load_literals(catalogue)))
    {
        return false;
    }
    const unsigned char *data = &catalogue.bytes[0];
    const size_t size = catalogue.bytes.size();
    size_t instance = catalogue.layout.instances;
    size_t statics = catalogue.layout.classes;
    for (unsigned long i = 0; i < catalogue.layout.class_count; ++i)
    {
        FVM_ABCInstance fields;
        FVM_ABCClass class_fields;
        if (fvm_abc_read_instance(data, size, instance, fields) != FVM_OK ||
            fvm_abc_read_class(data, size, statics, class_fields) != FVM_OK)
        {
            return false;
        }
        std::string name;
        const Space *space = qname(catalogue, fields.name, name);
        if (!space)
        {
            return false;
        }
        if (space->kind != FVM_ABC_PACKAGE_NS)
        {
            continue;
        }
        const std::string &uri = catalogue.strings[space->uri];
        const std::string owner = uri.empty() ? name : uri + "::" + name;
        const bool is_interface = (fields.flags & FVM_ABC_INSTANCE_INTERFACE) != 0;
        if (!is_interface)
        {
            std::printf("%s\tinstance\tconstructor\t%s\t\n", owner.c_str(), name.c_str());
        }
        const std::string interface_uri = is_interface && !uri.empty() ? uri + ":" + name : std::string();
        player9::Literals initialized;
        const bool scalar_init = literals && player9::class_literals(catalogue.bodies[class_fields.initializer],
                                                                     catalogue.constants, initialized);
        if (!print_traits(catalogue, owner, interface_uri, "instance", fields.trait_count, fields.traits, 0) ||
            !print_traits(catalogue, owner, interface_uri, "static", class_fields.trait_count, class_fields.traits,
                          scalar_init ? &initialized : 0))
        {
            return false;
        }
    }
    return std::ferror(stdout) == 0;
}

}


/* EN: Print all supplied ABC inventories, reporting the exact rejected file on failure.
 * RU: Вывести состав всех переданных ABC, указав отклонённый файл при ошибке. */
int main(int argc, char **argv)
{
    const bool literals = argc > 1 && !std::strcmp(argv[1], "--literals");
    const int first = literals ? 2 : 1;
    if (argc <= first)
    {
        std::fputs("Usage: flashvm_player9_members [--literals] FILE.abc...\n", stderr);
        return 2;
    }
    for (int i = first; i < argc; ++i)
    {
        if (!inspect(argv[i], literals))
        {
            std::fprintf(stderr, "Cannot read Player 9 catalogue traits from %s\n", argv[i]);
            return 1;
        }
    }
    return 0;
}
