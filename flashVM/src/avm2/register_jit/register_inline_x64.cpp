/* Copyright (c) 2026 bhgv
 * EN: Resolve native labels inside inlined AVM2 methods and debit their executed paths.
 * RU: Связывать машинные метки встроенных методов AVM2 и учитывать выполненные пути.
 */
#include "register_x64.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
namespace fvm_avm2
{
namespace register_x64
{


/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
bool InlineFlow::emit(const RegisterInstruction &ins)
{
    switch (ins.opcode)
    {
    case RegisterInlineLabel:
        labels_[ins.home] = bytes_.size();
        return true;
    case RegisterInlineJump:
    {
        const Link link = {jump(bytes_), ins.home};
        links_.push_back(link);
        return true;
    }
    case RegisterInlineDebit:
    {
        const unsigned char debit[] = {0x48, 0x81, 0xee}; /* sub rsi,imm32 */
        const unsigned char count[] = {0x48, 0x81, 0xc5}; /* add rbp,imm32 */
        append(bytes_, debit);
        word(bytes_, static_cast<uint32_t>(ins.home));
        append(bytes_, count);
        word(bytes_, static_cast<uint32_t>(ins.home));
        return true;
    }
    default:
        return false;
    }
}


/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void InlineFlow::branch(const RegisterInlineEdge &edge, const PredicateJumps &jumps)
{
    const Link ordered = {jumps.taken, edge.target};
    links_.push_back(ordered);
    if (jumps.unordered != NoRegisterValue)
    {
        if (edge.condition.unordered)
        {
            const Link unordered = {jumps.unordered, edge.target};
            links_.push_back(unordered);
        }
        else
        {
            relocate(bytes_, jumps.unordered, bytes_.size());
        }
    }
}


/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void InlineFlow::finish()
{
    for (size_t i = 0; i < links_.size(); ++i)
    {
        relocate(bytes_, links_[i].at, labels_[links_[i].label]);
    }
}
}
}
#endif
