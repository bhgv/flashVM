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
InlineFlow::InlineFlow(Bytes &bytes, size_t labels, bool bounded)
    : bytes_(bytes), labels_(labels), bounded_(bounded)
{
    if (bounded_)
    {
        const unsigned char save[] = {0x55, 0x31, 0xed}; /* push rbp; xor ebp,ebp */
        append(bytes_, save);
    }
}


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
        if (!ins.home)
        {
            return true;
        }
        work_immediate(bytes_, 0xc5, static_cast<uint32_t>(ins.home)); /* add rbp,imm */
        if (ins.literal)
        {
            /* EN: A resumable frame counts its own ABC separately from its helpers.
             * RU: Возобновляемый кадр считает свои команды отдельно от подвызываемых методов. */
            const unsigned char own[] = {0x48, 0x81, 0x87}; /* add qword [rdi+disp32],imm32 */
            append(bytes_, own);
            word(bytes_, static_cast<uint32_t>(ins.literal * sizeof(double)));
            word(bytes_, static_cast<uint32_t>(ins.home));
        }
        if (bounded_)
        {
            const unsigned char compare[] = {0x48, 0x39, 0xf5}; /* cmp rbp,rsi */
            append(bytes_, compare);
            failures_.push_back(conditional(bytes_, 0x87)); /* ja bailout */
        }
        return true;
    case RegisterInlineMark:
    {
        const unsigned char store[] = {0x48, 0xc7, 0x87}; /* mov qword [rdi+disp32],0 */
        append(bytes_, store);
        word(bytes_, static_cast<uint32_t>(ins.home * sizeof(double)));
        word(bytes_, 0);
        return true;
    }
    case RegisterInlineBudget:
    {
        const unsigned char remaining[] = {0x48, 0x89, 0xf0, 0x48, 0x29, 0xe8}; /* mov rax,rsi; sub rax,rbp */
        append(bytes_, remaining);
        work_immediate(bytes_, 0xf8, static_cast<uint32_t>(ins.literal)); /* cmp rax,imm */
        const Link enough = {conditional(bytes_, 0x83), ins.home}; /* jae */
        links_.push_back(enough);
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

/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void InlineFlow::finish_bounded()
{
    const unsigned char work[] = {0x48, 0x89, 0xe8}; /* mov rax,rbp */
    const unsigned char miss[] = {0x31, 0xc0};       /* xor eax,eax */
    append(bytes_, work);
    const size_t done = jump(bytes_);
    const size_t bailout = bytes_.size();
    append(bytes_, miss);
    relocate(bytes_, done, bytes_.size());
    bytes_.push_back(0x5d); /* pop rbp */
    for (size_t i = 0; i < failures_.size(); ++i)
    {
        relocate(bytes_, failures_[i], bailout);
    }
}
}
}
#endif
