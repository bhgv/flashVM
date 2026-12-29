/* Copyright (c) 2026 bhgv
 * EN: Share AMD64 encoding and live-value allocation between scalar register lanes.
 * RU: Общие команды AMD64 и размещение живых значений для скалярных регистровых путей.
 */
#ifndef FVM_AVM2_REGISTER_X64_HPP
#define FVM_AVM2_REGISTER_X64_HPP
#include "register_loop.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
namespace fvm_avm2
{
namespace register_x64
{

typedef fvm_detail::vector<unsigned char> Bytes;
const unsigned int NoMachineRegister = 16; /* One past the largest AMD64 register ordinal. */

/* EN: A scalar occupies a physical register or one transfer-cell offset.
 * RU: Скаляр находится в машинном регистре либо в ячейке переноса. */
struct Location
{
    unsigned int reg; /* Machine ordinal or NoMachineRegister. */
    size_t slot;      /* Scratch cell for spilled values. */
};

/* EN: Displacements emitted for a condition before its destinations are known.
 * RU: Смещения переходов до определения адресов назначения. */
struct PredicateJumps
{
    size_t taken;      /* Conditional jump for a true ordered result. */
    size_t unordered;  /* Optional NaN jump, or NoRegisterValue. */
};

/* EN: Resolve loop branches and emit the shared guest-work accounting on AMD64.
 * RU: Связать переходы цикла и выпустить общий учёт гостевых команд на AMD64. */
class Flow
{
public:
    /* EN: Prepare branch labels and reserve an inline-work result only if needed.
     * RU: Подготовить метки и зарезервировать результат учёта встроенных вызовов при необходимости. */
    Flow(Bytes &bytes, const RegisterLoop &loop, size_t &words, size_t stride);

    /* EN: Bind a block label and charge its original instruction count.
     * RU: Привязать метку блока и списать число его исходных команд. */
    void begin(size_t index);

    /* EN: Link one conditional pair or an unconditional destination.
     * RU: Связать пару условных переходов либо безусловное назначение. */
    void edge(size_t index, const PredicateJumps &jumps);

    /* EN: Emit back-edge admission, normal exit and inline-work writeback.
     * RU: Выпустить проверку повторной итерации, выход и запись работы встроенных вызовов. */
    void finish();

private:
    /* EN: A pending branch to one block label. / RU: Переход на ещё не разрешённую метку. */
    struct Link
    {
        size_t at;     /* rel32 displacement position. */
        size_t target; /* Native label ordinal, including exit and repeat. */
    };

    /* EN: Route a back edge through the work limit check.
     * RU: Провести обратный переход через проверку бюджета команд. */
    void connect(size_t at, size_t target);

    Bytes &bytes_;                    /* Current leaf machine code. */
    const RegisterLoop &loop_;        /* Basic blocks and their guest-work counts. */
    fvm_detail::vector<size_t> labels_; /* Native offset of each destination. */
    fvm_detail::vector<Link> links_;     /* Forward and backward rel32 fixups. */
    size_t inline_offset_;            /* Transfer offset for callee work, or NoRegisterValue. */
};

/* EN: Append a fixed sequence of AMD64 instruction bytes.
 * RU: Добавить фиксированную последовательность байтов команд AMD64. */
template <size_t Size>
void append(Bytes &bytes, const unsigned char (&code)[Size])
{
    for (size_t i = 0; i < Size; ++i)
    {
        bytes.push_back(code[i]);
    }
}

/* EN: Emit conversion from xmm into eax using the AVM2 modulo rule.
 * RU: Выпустить преобразование из xmm в eax по правилу AVM2. */
void to_word(Bytes &bytes, unsigned int xmm);


/* EN: Emit a word operation opcode on r10d and eax, returning the result in eax.
 * RU: Выпустить операцию opcode над r10d и eax, оставляя результат в eax. */
void word_arithmetic(Bytes &bytes, RegisterOpcode opcode);


/* EN: Emit an unboxed Number probe for the Dictionary in cell. Return the miss branch offset.
 * RU: Выпустить запрос Number к Dictionary в cell. Вернуть смещение перехода при промахе. */
size_t dictionary_read_number(Bytes &bytes, size_t cell);


/* EN: Emit an imm32 and return its offset for optional relocation.
 * RU: Выпустить imm32 и вернуть его смещение для возможной подстановки. */
size_t word(Bytes &bytes, uint32_t data = 0);

/* EN: Emit an AMD64 extension prefix when register or operand width requires it.
 * RU: Выпустить префикс AMD64 при расширении номера регистра или ширины операнда. */
void rex(Bytes &bytes, unsigned int reg, unsigned int rm, bool wide = false);

/* EN: Emit a conditional jump and return the displacement location.
 * RU: Выпустить условный переход и вернуть смещение его операнда. */
size_t conditional(Bytes &bytes, unsigned char condition);

/* EN: Emit a jump and return its displacement location.
 * RU: Выпустить безусловный переход и вернуть смещение его операнда. */
size_t jump(Bytes &bytes);

/* EN: Resolve one relative displacement after both labels are known.
 * RU: Разрешить относительное смещение, когда известны обе метки. */
void relocate(Bytes &bytes, size_t at, size_t target);

/* EN: Emit the completion flag and constant-work back edge after the comparison.
 * RU: Выпустить флаг завершения и обратный переход после сравнения в линейном цикле. */
void linear_back_edge(Bytes &bytes, const RegisterCondition &condition, const PredicateJumps &jumps, size_t start);

/* EN: Debit one iteration from the linear leaf's budget.
 * RU: Вычесть одну итерацию из бюджета линейного цикла. */
void debit_iteration(Bytes &bytes);

/* EN: Finish a forward fragment and debit its only passage.
 * RU: Завершить прямой участок и учесть единственный проход. */
void complete_region(Bytes &bytes);

/* EN: Move one machine word between registers or rdi-relative transfer cells.
 * RU: Перенести машинное слово между регистрами или ячейками относительно rdi. */
void move_word(Bytes &bytes, Location target, Location source, size_t stride);

/* EN: Assign explicit virtual values to temporaries or growing spill slots.
 * Optional lanes selects only the values in one physical register bank.
 * RU: Поместить виртуальные значения во временные регистры либо расширяемые слоты.
 * Необязательный lanes выбирает значения одного банка машинных регистров. */
void allocate(const RegisterLoop &loop, const unsigned int *temporaries, size_t count,
              fvm_detail::vector<Location> &values, size_t &words, const unsigned char *lanes = 0,
              unsigned char lane = 0);
}
}
#endif
#endif
