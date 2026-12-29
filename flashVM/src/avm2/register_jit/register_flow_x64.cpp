/* Copyright (c) 2026 bhgv
 * EN: Emit AVM2 loop control edges and exact per-block guest-work accounting on AMD64.
 * RU: Выпускать переходы циклов AVM2 и точный учёт гостевых команд по блокам на AMD64.
 */
#include "register_x64.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
namespace fvm_avm2
{
namespace register_x64
{
namespace
{
/* EN: Set the ordinary exit flag in transfer cell zero.
 * RU: Записать признак штатного выхода в нулевую ячейку переноса. */
void complete(Bytes &bytes)
{
    const unsigned char marker[] = {0xc7, 0x07, 1, 0, 0, 0}; /* mov dword [rdi],1 */
    append(bytes, marker);
}
}

/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void debit_iteration(Bytes &bytes)
{
    const unsigned char decrement[] = {0x48, 0x83, 0xee, 0x01}; /* sub rsi,1 */
    append(bytes, decrement);
}

/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void complete_region(Bytes &bytes)
{
    debit_iteration(bytes);
    complete(bytes);
}

/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void linear_back_edge(Bytes &bytes, const RegisterCondition &condition, const PredicateJumps &jumps, size_t start)
{
    const size_t fallthrough = bytes.size();
    complete(bytes);
    const size_t exit = jump(bytes);
    const size_t repeat = bytes.size();
    if (jumps.unordered != NoRegisterValue)
    {
        relocate(bytes, jumps.unordered, condition.unordered ? repeat : fallthrough);
    }
    relocate(bytes, jumps.taken, repeat);
    const unsigned char remaining[] = {0x48, 0x85, 0xf6}; /* test rsi,rsi */
    append(bytes, remaining);
    relocate(bytes, conditional(bytes, 0x85), start);
    relocate(bytes, exit, bytes.size());
}

/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
Flow::Flow(Bytes &bytes, const RegisterLoop &loop, size_t &words, size_t stride)
    : bytes_(bytes), loop_(loop), labels_(loop.blocks.empty() ? 0 : loop.blocks.size() + 2),
      inline_offset_(NoRegisterValue)
{
    if (!loop.blocks.empty() && (loop.inline_work || loop.routed_work))
    {
        inline_offset_ = words * stride;
        words += sizeof(unsigned long) / stride;
        const unsigned char save[] = {0x55, 0x31, 0xed}; /* push rbp; xor ebp,ebp */
        append(bytes_, save);
    }
}

/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void Flow::begin(size_t index)
{
    labels_[index] = bytes_.size();
    const RegisterBlock &block = loop_.blocks[index];
    const unsigned char debit[] = {0x48, 0x81, 0xee}; /* sub rsi,imm32 */
    append(bytes_, debit);
    word(bytes_, static_cast<uint32_t>(block.work));
    if (block.inline_work)
    {
        const unsigned char count[] = {0x48, 0x81, 0xc5}; /* add rbp,imm32 */
        append(bytes_, count);
        word(bytes_, static_cast<uint32_t>(block.inline_work));
    }
}

/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void Flow::connect(size_t at, size_t target)
{
    const Link link = {at, target ? target : loop_.blocks.size() + 1};
    links_.push_back(link);
}

/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void Flow::edge(size_t index, const PredicateJumps &jumps)
{
    const RegisterBlock &block = loop_.blocks[index];
    const size_t next_in_code = index + 1;
    if (jumps.unordered != NoRegisterValue)
    {
        connect(jumps.unordered, block.condition.unordered ? block.taken : block.next);
    }
    if (jumps.taken != NoRegisterValue)
    {
        connect(jumps.taken, block.taken);
    }
    const size_t fallthrough = jumps.taken != NoRegisterValue ? block.next : block.taken;
    if (fallthrough != next_in_code || next_in_code == loop_.blocks.size())
    {
        connect(jump(bytes_), fallthrough);
    }
}

/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void Flow::finish()
{
    const size_t count = loop_.blocks.size();
    labels_[count + 1] = bytes_.size();
    if (loop_.maximum_work <= INT32_MAX)
    {
        const unsigned char budget[] = {0x48, 0x81, 0xfe}; /* cmp rsi,imm32 */
        append(bytes_, budget);
        word(bytes_, static_cast<uint32_t>(loop_.maximum_work));
    }
    else
    {
        const unsigned char immediate[] = {0x48, 0xb8}; /* movabs rax,imm64 */
        const unsigned char budget[] = {0x48, 0x39, 0xc6}; /* cmp rsi,rax */
        append(bytes_, immediate);
        word(bytes_, static_cast<uint32_t>(loop_.maximum_work));
        word(bytes_, static_cast<uint32_t>(loop_.maximum_work >> 32));
        append(bytes_, budget);
    }
    relocate(bytes_, conditional(bytes_, 0x83), labels_[0]); /* jae header */
    const size_t suspend = jump(bytes_);
    labels_[count] = bytes_.size();
    complete(bytes_);
    relocate(bytes_, suspend, bytes_.size());
    for (size_t i = 0; i < links_.size(); ++i)
    {
        relocate(bytes_, links_[i].at, labels_[links_[i].target]);
    }
    if (inline_offset_ != NoRegisterValue)
    {
        const unsigned char store[] = {0x48, 0x89, 0xaf}; /* mov [rdi+disp32],rbp */
        append(bytes_, store);
        word(bytes_, static_cast<uint32_t>(inline_offset_));
        bytes_.push_back(0x5d); /* pop rbp */
    }
}
}
}
#endif
