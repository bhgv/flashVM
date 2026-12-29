/* Copyright (c) 2026 bhgv
 * EN: Pass the rooted Dictionary in rdi and the moving Number key in xmm0.
 * RU: Передавать удерживаемый Dictionary в rdi и числовой ключ в xmm0.
 */
#include "register_x64.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
#include "../dictionary_index.hpp"
#include <cstring>

namespace fvm_avm2
{
namespace register_x64
{


/* [GC:] EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
size_t dictionary_read_number(Bytes &bytes, size_t cell)
{
    const double *(*probe)(FVM_Object *, double) = DictionaryIndex::number;
    uint64_t address;
    std::memcpy(&address, &probe, sizeof(address));
    /* EN: The callee cannot allocate or enter the VM. Preserve the frame and
     * remaining iterations. Two saves keep the SysV stack aligned for call.
     * RU: Функция не выделяет память и не входит в VM. Сохранить кадр и остаток
     * итераций. Два сохранения поддерживают выравнивание стека SysV. */
    const unsigned char setup[] = {0x57, 0x56, 0x48, 0x8b, 0xbf}; /* push rdi,rsi; mov rdi,[rdi+disp32] */
    append(bytes, setup);
    word(bytes, static_cast<uint32_t>(cell * sizeof(double)));
    const unsigned char target[] = {0x48, 0xb8}; /* movabs rax,imm64 */
    append(bytes, target);
    word(bytes, static_cast<uint32_t>(address));
    word(bytes, static_cast<uint32_t>(address >> 32));
    const unsigned char invoke[] = {0xff, 0xd0, 0x5e, 0x5f, 0x48, 0x85, 0xc0}; /* call rax; pop rsi,rdi; test rax,rax */
    append(bytes, invoke);
    const size_t miss = conditional(bytes, 0x84); /* jz before charging this iteration */
    const unsigned char result[] = {0xf2, 0x0f, 0x10, 0x00}; /* movsd xmm0,[rax] */
    append(bytes, result);
    return miss;
}
}
}
#endif
