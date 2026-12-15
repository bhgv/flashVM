/* Copyright (c) 2026 bhgv
 * EN: Assemble ABC that binds a class to an imported SWF character.
 * RU: Собирать ABC для привязки класса к импортированному символу SWF.
 */
#ifndef FVM_TEST_SWF_IMPORT_CLASS_FIXTURE_HPP
#define FVM_TEST_SWF_IMPORT_CLASS_FIXTURE_HPP
#include "avm2_fixture.hpp"

namespace swf_import_class
{
using avm2_test::Bytes;
using avm2_test::body;
using avm2_test::string;


/* EN: Declare LinkedTile extending base from package. Its constructor traces property after super().
 * RU: Объявить LinkedTile с базой base из package. После super() конструктор выводит property. */
inline Bytes declare(const char *package, const char *base, const char *property, bool truth)
{
    const unsigned char version[] = {16, 0, 46, 0, 1, 1, 1, 6};
    Bytes abc(version, version + sizeof(version));
    string(abc, package);
    string(abc, base);
    string(abc, "LinkedTile");
    string(abc, "trace");
    string(abc, property);
    const unsigned char declarations[] = {
        3, 0x16, 0, 0x16, 1, 1,              /* Public and native package namespaces. */
        5, 0x07, 2, 2, 0x07, 1, 3, 0x07, 1, 4, 0x07, 1, 5,
        3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 1, 2, 1, 1, 0, 2, 0,              /* One sealed class, instance initializer 2. */
        1, 0,                                /* Static initializer 1 and no static traits. */
        1, 0, 1, 2, 4, 1, 0, 3              /* One script with a class trait and three method bodies. */
    };
    abc.insert(abc.end(), declarations, declarations + sizeof(declarations));
    const unsigned char script[] = {0xd0, 0x30, 0xd0, 0x60, 1, 0x2a, 0x30, 0x58, 0, 0x1d, 0x68, 2, 0x47};
    const unsigned char clinit[] = {0x47};
    const unsigned char read[] = {0xd0, 0x49, 0, 0x5d, 3, 0xd0, 0x66, 4};
    const unsigned char trace[] = {0x4f, 3, 1, 0x47};
    Bytes ctor(read, read + sizeof(read));
    if (truth)
    {
        ctor.push_back(0x76); /* Convert the button state to a Boolean for the trace. */
    }
    ctor.insert(ctor.end(), trace, trace + sizeof(trace));
    body(abc, 0, 3, 1, 0, 2, script, sizeof(script));
    body(abc, 1, 0, 1, 2, 2, clinit, sizeof(clinit));
    body(abc, 2, 2, 1, 3, 3, &ctor[0], ctor.size());
    return abc;
}


/* EN: Construct one LinkedTile from a later eager block after its SymbolClass is registered.
 * RU: Создать LinkedTile из последующего немедленного блока после регистрации SymbolClass. */
inline Bytes instantiate()
{
    const unsigned char version[] = {16, 0, 46, 0, 1, 1, 1, 2};
    Bytes abc(version, version + sizeof(version));
    string(abc, "LinkedTile");
    const unsigned char declarations[] = {
        2, 0x16, 0, 1, 2, 0x07, 1, 1, /* Public namespace and class QName. */
        1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1
    };
    abc.insert(abc.end(), declarations, declarations + sizeof(declarations));
    const unsigned char script[] = {0xd0, 0x30, 0x60, 1, 0x42, 0, 0x29, 0x47};
    body(abc, 0, 1, 1, 0, 1, script, sizeof(script));
    return abc;
}
}
#endif
