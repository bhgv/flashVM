/* Copyright (c) 2026 bhgv
 * [GC:] EN: Address approved Number vector elements without calling a helper in the loop.
 * RU: Адресовать проверенные элементы числового Vector без вызова функции в цикле.
 */
#include "register_x64.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
#include <cstddef>

namespace fvm_avm2
{
namespace register_x64
{


/* [GC:] EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void dense_address(Bytes &bytes, size_t cell, bool integer, fvm_detail::vector<size_t> &misses)
{
    if (integer)
    {
        const unsigned char widen[] = {0x48, 0x98}; /* cdqe */
        append(bytes, widen);
    }
    else
    {
        const unsigned char exact[] = {
            0xf2, 0x48, 0x0f, 0x2c, 0xc0, /* cvttsd2si rax,xmm0 */
            0xf2, 0x48, 0x0f, 0x2a, 0xc8, /* cvtsi2sd xmm1,rax */
            0x66, 0x0f, 0x2e, 0xc1        /* ucomisd xmm0,xmm1 */
        };
        append(bytes, exact);
        misses.push_back(conditional(bytes, 0x8a)); /* jp unordered */
        misses.push_back(conditional(bytes, 0x85)); /* jne fractional or overflow */
    }
    const unsigned char compare[] = {0x48, 0x3b, 0x87}; /* cmp rax,[rdi+disp32] */
    append(bytes, compare);
    word(bytes, static_cast<uint32_t>((cell + 1) * sizeof(double)));
    misses.push_back(conditional(bytes, 0x83)); /* jae also rejects negative indices */
    const unsigned char scale[] = {0x48, 0x69, 0xd0}; /* imul rdx,rax,sizeof(FVM_Value) */
    append(bytes, scale);
    word(bytes, sizeof(FVM_Value));
    const unsigned char base[] = {0x48, 0x03, 0x97}; /* add rdx,[rdi+disp32] */
    append(bytes, base);
    word(bytes, static_cast<uint32_t>(cell * sizeof(double)));
    const unsigned char type[] = {0x81, 0xba}; /* cmp dword [rdx+type],FVM_VALUE_NUMBER */
    append(bytes, type);
    word(bytes, offsetof(FVM_Value, type));
    word(bytes, FVM_VALUE_NUMBER);
    misses.push_back(conditional(bytes, 0x85));
    const unsigned char metadata[] = {0x48, 0x83, 0xba}; /* cmp qword [rdx+metatable],0 */
    append(bytes, metadata);
    word(bytes, offsetof(FVM_Value, metatable));
    bytes.push_back(0);
    misses.push_back(conditional(bytes, 0x85));
}


/* [GC:] EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void dense_number(Bytes &bytes, bool store)
{
    const unsigned char prefix[] = {0xf2, 0x0f}; /* movsd xmm0,[rdx+number] or reverse */
    append(bytes, prefix);
    bytes.push_back(store ? 0x11 : 0x10);
    bytes.push_back(0x82);
    word(bytes, offsetof(FVM_Value, number));
}
}
}
#endif
