/* Copyright (c) 2026 bhgv
 * EN: Pass a rooted container in rdi, its index in xmm0 and a new Number in xmm1.
 * RU: Передавать удерживаемый контейнер в rdi, индекс в xmm0 и новое число в xmm1.
 */
#include "register_x64.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
#include "../dictionary_index.hpp"
#include "../numeric_index.hpp"
#include <cstring>

namespace fvm_avm2
{
namespace register_x64
{


/* [GC:] EN: The entry guard admits only a numeric sequence or an indexed Dictionary.
 * RU: Входная проверка допускает только числовой контейнер или индексированный Dictionary. */
static const double *read_index(FVM_Object *owner, double key)
{
    return owner->resource_kind == FVM_RESOURCE_ARRAY || owner->resource_kind == FVM_RESOURCE_AVM2_VECTOR ?
        sequence_read(owner, key) : DictionaryIndex::number(owner, key);
}


/* [GC:] EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
size_t indexed_number(Bytes &bytes, size_t cell, bool store)
{
    uint64_t address;
    if (store)
    {
        const double *(*write)(FVM_Object *, double, double) = sequence_write;
        std::memcpy(&address, &write, sizeof(address));
    }
    else
    {
        const double *(*read)(FVM_Object *, double) = read_index;
        std::memcpy(&address, &read, sizeof(address));
    }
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
    const size_t miss = conditional(bytes, 0x84); /* jz to the budget and frame exit */
    if (!store)
    {
        const unsigned char result[] = {0xf2, 0x0f, 0x10, 0x00}; /* movsd xmm0,[rax] */
        append(bytes, result);
    }
    return miss;
}


/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
IndexExits::IndexExits(const fvm_detail::vector<RegisterIndexExit> &exits) : exits_(exits)
{
}


/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void IndexExits::record(size_t instruction)
{
    if (ends_.size() < exits_.size() && exits_[ends_.size()].instruction == instruction)
    {
        ends_.push_back(branches.size());
    }
}


/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void IndexExits::finish(Bytes &bytes, size_t writeback) const
{
    size_t i = 0;
    for (size_t site = 0; site < ends_.size();)
    {
        const RegisterIndexExit &exit = exits_[site];
        /* EN: A store expression's read and write guards share its entry PC.
         * RU: Проверки чтения и записи выражения используют общий PC входа. */
        do
        {
            for (; i < ends_[site]; ++i)
            {
                relocate(bytes, branches[i], bytes.size());
            }
            ++site;
        }
        while (site < ends_.size() && exits_[site].pc == exit.pc);
        const unsigned char marker[] = {0xc7, 0x07}; /* mov dword [rdi], pc+2 */
        append(bytes, marker);
        word(bytes, static_cast<uint32_t>(exit.pc + 2));
        /* EN: The high half of the 64-bit outcome distinguishes an index
         * miss from a budget stop at exactly the same ABC position.
         * RU: Старшая половина результата отличает отказ индекса от
         * исчерпания бюджета на той же позиции ABC. */
        const unsigned char miss[] = {0xc6, 0x47, sizeof(uint32_t), 1}; /* mov byte [rdi+4],1 */
        append(bytes, miss);
        work_immediate(bytes, 0xc6, static_cast<uint32_t>(exit.refund)); /* add rsi */
        if (exit.calls)
        {
            work_immediate(bytes, 0xed, static_cast<uint32_t>(exit.calls)); /* sub rbp */
        }
        relocate(bytes, jump(bytes), writeback);
    }
    for (; i < branches.size(); ++i)
    {
        relocate(bytes, branches[i], writeback);
    }
}
}
}
#endif
