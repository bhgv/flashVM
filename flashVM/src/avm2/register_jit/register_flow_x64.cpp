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
/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void publish_outcome(Bytes &bytes, uint32_t outcome)
{
    const unsigned char marker[] = {0xc7, 0x07}; /* mov dword [rdi],imm32 */
    append(bytes, marker);
    word(bytes, outcome);
}


/* EN: Apply a nonnegative guest work immediate to a 64-bit register using
 * the supplied ModR/M grouping and destination. Values through 127 fit the
 * sign-extended short encoding.
 * RU: Применить неотрицательный объём гостевой работы к 64-битному регистру.
 * operand задаёт ModR/M. Значения до 127 помещаются в знаковый короткий код. */
void work_immediate(Bytes &bytes, unsigned char operand, uint32_t work)
{
    const bool short_form = work <= 127;
    bytes.push_back(0x48);
    bytes.push_back(short_form ? 0x83 : 0x81);
    bytes.push_back(operand);
    if (short_form)
    {
        bytes.push_back(static_cast<unsigned char>(work));
    }
    else
    {
        word(bytes, work);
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
    publish_outcome(bytes, RegisterLeafComplete);
}

/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void linear_back_edge(Bytes &bytes, const RegisterCondition &condition, const PredicateJumps &jumps, size_t start)
{
    const size_t fallthrough = bytes.size();
    publish_outcome(bytes, RegisterLeafComplete);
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
    : bytes_(bytes), loop_(loop), labels_(loop.blocks.empty() ? 0 : loop.blocks.size() + 3),
      budget_offset_(NoRegisterValue), inline_offset_(NoRegisterValue), stride_(stride),
      marked_flags_(loop.write_predicates.empty() ? 0 : loop.homes.size())
{
    if ((!loop.once || loop.sliced) && loop.maximum_work.expression)
    {
        budget_offset_ = words * stride;
        words += sizeof(unsigned long) / stride;
        if (!loop.sliced)
        {
            const unsigned char store[] = {0x48, 0x89, 0x8f}; /* mov [rdi+disp32],rcx */
            append(bytes_, store);
            word(bytes_, static_cast<uint32_t>(budget_offset_));
        }
    }
    if (!loop.blocks.empty() && (loop.inline_work || loop.inline_labels))
    {
        inline_offset_ = words * stride;
        words += sizeof(unsigned long) / stride;
        const unsigned char save[] = {0x55, 0x31, 0xed}; /* push rbp; xor ebp,ebp */
        append(bytes_, save);
        if (loop.indexed)
        {
            /* EN: Balance the extra rbp save before a SysV index helper call.
             * RU: Компенсировать сохранение rbp перед вызовом индексной функции SysV. */
            bytes_.push_back(0x55); /* push rbp */
        }
    }
    if (loop.sliced)
    {
        /* EN: RCX is the native continuation marker. Its zero value starts
         * the method at the original entry after loading the transfer cells.
         * RU: RCX хранит машинную метку продолжения. Ноль запускает метод
         * с исходного входа после загрузки ячеек переноса. */
        const unsigned char initial[] = {0x85, 0xc9}; /* test ecx,ecx */
        append(bytes_, initial);
        connect(conditional(bytes_, 0x84), 0);
        for (size_t i = 0; i < loop.slices.size(); ++i)
        {
            if (loop.slices[i].work)
            {
                const unsigned char compare[] = {0x81, 0xf9}; /* cmp ecx,imm32 */
                append(bytes_, compare);
                word(bytes_, register_leaf_resume(loop.slices[i].pc));
                connect(conditional(bytes_, 0x84), i);
            }
        }
        connect(jump(bytes_), loop.blocks.size() + 2);
    }
}

/* EN: Write one Boolean byte to the transfer cell at offset from rdi.
 * RU: Записать булев байт в ячейку обмена со смещением offset от rdi. */
static void store_predicate(Bytes &bytes, size_t offset, bool value)
{
    const unsigned char store[] = {0xc6, 0x87}; /* mov byte [rdi+disp32],imm8 */
    append(bytes, store);
    word(bytes, static_cast<uint32_t>(offset));
    bytes.push_back(value ? RegisterBooleanTrue : RegisterBooleanFalse);
}


/* EN: Return the remaining guest budget in rax after subtracting the callee
 * work accumulated in rbp. Leave both original counters intact.
 * RU: Получить в rax остаток бюджета за вычетом работы вызовов в rbp.
 * Сохранить исходные значения обоих счётчиков. */
static void remaining_after_calls(Bytes &bytes)
{
    const unsigned char remaining[] = {0x48, 0x89, 0xf0, 0x48, 0x29, 0xe8}; /* mov rax,rsi; sub rax,rbp */
    append(bytes, remaining);
}


/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void Flow::record_write(const RegisterInstruction &op)
{
    if (!loop_.sliced || op.opcode != RegisterWrite)
    {
        return;
    }
    const RegisterSource source = loop_.homes[op.home].source;
    const bool field_exit = source == FieldSource && (loop_.indexed || loop_.inline_labels);
    if (field_exit || source == ReceiverSource ||
        ((loop_.indexed || !loop_.nested_exits.empty()) && source == TrueLocalSource))
    {
        store_predicate(bytes_, loop_.write_predicates[op.home] * stride_, true);
    }
}


/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void Flow::begin(size_t index)
{
    labels_[index] = bytes_.size();
    if (loop_.sliced && loop_.slices[index].work)
    {
        const RegisterSlice &slice = loop_.slices[index];
        const bool calls = inline_offset_ != NoRegisterValue;
        if (calls)
        {
            remaining_after_calls(bytes_);
        }
        if (slice.dynamic)
        {
            const unsigned char budget[] = {0x48, 0x3b, static_cast<unsigned char>(calls ? 0x87 : 0xb7)};
            append(bytes_, budget); /* cmp rax or rsi,[rdi+disp32] */
            word(bytes_, static_cast<uint32_t>(budget_offset_));
        }
        else
        {
            work_immediate(bytes_, calls ? 0xf8 : 0xfe, static_cast<uint32_t>(slice.work)); /* cmp rax or rsi */
        }
        const size_t enough = conditional(bytes_, 0x83); /* jae passage */
        publish_outcome(bytes_, register_leaf_resume(slice.pc));
        connect(jump(bytes_), loop_.blocks.size() + 2);
        relocate(bytes_, enough, bytes_.size());
    }
    const RegisterBlock &block = loop_.blocks[index];
    if (block.work)
    {
        work_immediate(bytes_, 0xee, static_cast<uint32_t>(block.work - block.inline_work)); /* sub rsi */
    }
    if (block.inline_work)
    {
        work_immediate(bytes_, 0xc5, static_cast<uint32_t>(block.inline_work)); /* add rbp */
    }
    if (!loop_.write_predicates.empty() && !loop_.indexed && loop_.nested_exits.empty())
    {
        /* EN: Emit one store per flag for straight-line effects. Fields
         * written within an inlined branch keep a flag at the actual write.
         * RU: Однократно записать флаг для прямолинейных эффектов. Поля
         * внутри встроенной ветви отмечать на фактической записи. */
        const size_t first = index ? loop_.blocks[index - 1].end : 0;
        for (size_t i = first; i < block.end; ++i)
        {
            const RegisterInstruction &ins = loop_.instructions[i];
            if (ins.opcode != RegisterWrite ||
                (loop_.inline_labels && loop_.homes[ins.home].source == FieldSource))
            {
                continue;
            }
            const unsigned int flag = loop_.write_predicates[ins.home];
            if (flag && loop_.homes[flag - 1].slot == NoRegisterValue && marked_flags_[flag - 1] != index + 1)
            {
                store_predicate(bytes_, flag * stride_, true);
                marked_flags_[flag - 1] = index + 1;
            }
        }
    }
}


/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void Flow::nested_exit(size_t index)
{
    const RegisterNestedExit &exit = loop_.nested_exits[index];
    if (exit.refund)
    {
        work_immediate(bytes_, 0xc6, static_cast<uint32_t>(exit.refund)); /* add rsi,imm */
    }
    const size_t inline_refund = exit.refund_calls + exit.refund_frame;
    if (inline_refund)
    {
        work_immediate(bytes_, 0xed, static_cast<uint32_t>(inline_refund)); /* sub rbp,imm */
    }
    publish_outcome(bytes_, register_leaf_resume(exit.next));
    const unsigned char marker[] = {0xc7, 0x47, RegisterLeafDetailOffset}; /* mov dword [rdi+4],imm32 */
    append(bytes_, marker);
    word(bytes_, static_cast<uint32_t>(index + RegisterLeafNestedBase));
    connect(jump(bytes_), loop_.blocks.size() + 2);
}


/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void Flow::connect(size_t at, size_t target)
{
    const Link link = {at, target || loop_.sliced ? target : loop_.blocks.size() + 1};
    links_.push_back(link);
}


/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void Flow::materialize(const RegisterBlock &block, const PredicateJumps &jumps)
{
    const size_t untaken = bytes_.size();
    const size_t offset = block.boolean_cell * stride_;
    store_predicate(bytes_, offset, block.inverted);
    connect(jump(bytes_), block.next);
    const size_t taken = bytes_.size();
    relocate(bytes_, jumps.taken, taken);
    if (jumps.unordered != NoRegisterValue)
    {
        relocate(bytes_, jumps.unordered, block.condition.unordered ? taken : untaken);
    }
    store_predicate(bytes_, offset, !block.inverted);
    if (!block.resume_pc)
    {
        connect(jump(bytes_), block.taken);
        return;
    }
    if (block.resume_jump)
    {
        debit_iteration(bytes_);
    }
    publish_outcome(bytes_, register_leaf_resume(block.resume_pc));
    connect(jump(bytes_), loop_.blocks.size() + 2);
}


/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void Flow::edge(size_t index, const PredicateJumps &jumps)
{
    const RegisterBlock &block = loop_.blocks[index];
    if (block.boolean_cell && (!loop_.returns || loop_.sliced))
    {
        materialize(block, jumps);
        return;
    }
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
    if (fallthrough != next_in_code || (!loop_.once && next_in_code == loop_.blocks.size()))
    {
        connect(jump(bytes_), fallthrough);
    }
}

/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
size_t Flow::repeat()
{
    const bool counted_calls = inline_offset_ != NoRegisterValue;
    if (counted_calls)
    {
        /* EN: Routed callee blocks debit rbp. Reconcile only at the enclosing back edge.
         * RU: Блоки встроенных методов списывают работу в rbp. Сверяем её на внешнем переходе. */
        remaining_after_calls(bytes_);
    }
    if (budget_offset_ != NoRegisterValue)
    {
        const unsigned char budget[] = {0x48, 0x3b, 0x87}; /* cmp rax,[rdi+disp32] */
        append(bytes_, budget);
        word(bytes_, static_cast<uint32_t>(budget_offset_));
    }
    else if (loop_.maximum_work.fixed <= 127)
    {
        work_immediate(bytes_, counted_calls ? 0xf8 : 0xfe,
            static_cast<uint32_t>(loop_.maximum_work.fixed)); /* cmp rax or rsi */
    }
    else if (loop_.maximum_work.fixed <= FVM_INT32_MAX_LONG)
    {
        bytes_.push_back(0x48);
        if (counted_calls)
        {
            bytes_.push_back(0x3d); /* cmp rax,imm32 */
        }
        else
        {
            bytes_.push_back(0x81); /* cmp rsi,imm32 */
            bytes_.push_back(0xfe);
        }
        word(bytes_, static_cast<uint32_t>(loop_.maximum_work.fixed));
    }
    else
    {
        const unsigned char immediate[] = {0x48, 0xba}; /* movabs rdx,imm64 */
        const unsigned char budget[] = {0x48, 0x39}; /* cmp rax or rsi,rdx */
        append(bytes_, immediate);
        word(bytes_, static_cast<uint32_t>(loop_.maximum_work.fixed));
        word(bytes_, static_cast<uint32_t>(loop_.maximum_work.fixed >> 32));
        append(bytes_, budget);
        bytes_.push_back(counted_calls ? 0xd0 : 0xd6);
    }
    relocate(bytes_, conditional(bytes_, 0x83), labels_[0]); /* jae header */
    return jump(bytes_);
}


/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
size_t Flow::finish()
{
    const size_t count = loop_.blocks.size();
    labels_[count + 1] = bytes_.size();
    const size_t suspend = loop_.once || loop_.sliced ? NoRegisterValue : repeat();
    labels_[count] = bytes_.size();
    publish_outcome(bytes_, RegisterLeafComplete);
    if (suspend != NoRegisterValue)
    {
        relocate(bytes_, suspend, bytes_.size());
    }
    labels_[count + 2] = bytes_.size();
    for (size_t i = 0; i < links_.size(); ++i)
    {
        relocate(bytes_, links_[i].at, labels_[links_[i].target]);
    }
    if (inline_offset_ != NoRegisterValue)
    {
        const unsigned char store[] = {0x48, 0x29, 0xee, 0x48, 0x89, 0xaf}; /* sub rsi,rbp; mov [rdi+disp32],rbp */
        append(bytes_, store);
        word(bytes_, static_cast<uint32_t>(inline_offset_));
        if (loop_.indexed)
        {
            bytes_.push_back(0x5d); /* pop alignment word */
        }
        bytes_.push_back(0x5d); /* pop rbp */
    }
    return labels_[count + 2];
}
}
}
#endif
