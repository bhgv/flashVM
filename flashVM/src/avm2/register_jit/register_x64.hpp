/* Copyright (c) 2026 bhgv
 * EN: Share AMD64 encoding and live-value allocation between scalar register lanes.
 * RU: Общие команды AMD64 и размещение живых значений для скалярных регистровых путей.
 */
#ifndef FVM_AVM2_REGISTER_X64_HPP
#define FVM_AVM2_REGISTER_X64_HPP
#include "register_loop.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
#include "../../core/numeric_constants.h"
#define FVM_AVM2_X64_PUSH_REG_BASE 0x50U /* AMD64 push r64 opcode plus the low register bits. */
#define FVM_AVM2_X64_POP_REG_BASE 0x58U  /* AMD64 pop r64 opcode plus the low register bits. */
#define FVM_AVM2_X64_REG_LOW_MASK 0x07U  /* Register bits encoded in the opcode below REX.B. */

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


/* EN: Track physical locations and lane membership for mixed scalar values.
 * RU: Хранить размещение и принадлежность к числовому пути для смешанных скаляров. */
struct MixedRegisters
{
    fvm_detail::vector<Location> homes;  /* Local homes in GPRs, XMM registers or memory. */
    fvm_detail::vector<Location> values; /* Compiler virtual values in the two register banks. */
    fvm_detail::vector<unsigned char> word; /* Set for virtual values whose payload is Int32. */
    fvm_detail::vector<unsigned char> bounded; /* Number known to fit a signed 64-bit conversion. */
};

/* EN: Allocate mixed values and keep live registers across direct Vector accesses.
 * RU: Разместить смешанные значения и сохранить регистры при прямом доступе к Vector. */
void assign_mixed(const RegisterLoop &loop, MixedRegisters &registers, size_t &words);


/* EN: Save the used callee-saved word temporaries of a callback-free leaf.
 * RU: Сохранять использованные callee-saved регистры слов в участке без вызовов. */
class WordSaves
{
public:
    /* EN: Build a save mask from allocated values. With lanes, only word values
     * name GPRs. Without selective, retain the established call-frame alignment.
     * RU: Построить маску из размещённых значений. При lanes только слова
     * указывают GPR. Без selective сохранить прежнее выравнивание кадра вызова. */
    WordSaves(const fvm_detail::vector<Location> &values, const unsigned char *lanes, bool selective);

    /* EN: Append saves to bytes, or append restores in reverse order.
     * RU: Добавить в bytes сохранения либо восстановления в обратном порядке. */
    void emit(Bytes &bytes, bool restore) const;

private:
    unsigned int mask_; /* Physical register bits, interpreted over WordTemporaries. */
};


/* EN: Check an index in eax or xmm0 and put its guarded element address in rdx.
 * RU: Проверить индекс из eax или xmm0 и поместить адрес элемента в rdx. */
void dense_address(Bytes &bytes, size_t cell, bool integer, fvm_detail::vector<size_t> &misses);


/* EN: Transfer one checked Number between xmm0 and the element in rdx.
 * RU: Перенести проверенный Number между xmm0 и элементом по адресу в rdx. */
void slot_number(Bytes &bytes, bool store);


/* EN: Load the field address from cell into rdx before a direct slot operation.
 * RU: Загрузить адрес поля из cell в rdx перед прямым доступом к ячейке. */
void field_address(Bytes &bytes, size_t cell);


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


    /* EN: Mark the actual store in op when a branch or index guard can skip it.
     * RU: Отметить исполненную запись op, которую можно обойти по ветви или отказу проверки. */
    void record_write(const RegisterInstruction &op);


    /* EN: Link one conditional pair or an unconditional destination.
     * RU: Связать пару условных переходов либо безусловное назначение. */
    void edge(size_t index, const PredicateJumps &jumps);

    /* EN: Emit exit accounting and return its entry for partial index exits.
     * RU: Выпустить учёт работы при выходе и вернуть его начало для отказов индекса. */
    size_t finish();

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

    /* EN: Store both Boolean outcomes and route a taken path to its ABC continuation.
     * RU: Сохранить оба булева результата и провести взятую ветвь к продолжению ABC. */
    void materialize(const RegisterBlock &block, const PredicateJumps &jumps);

    /* EN: Emit the budget test for another iteration and return its suspend jump.
     * RU: Выпустить проверку бюджета следующей итерации и вернуть переход при остановке. */
    size_t repeat();

    Bytes &bytes_;                    /* Current leaf machine code. */
    const RegisterLoop &loop_;        /* Basic blocks and their guest-work counts. */
    fvm_detail::vector<size_t> labels_; /* Native offset of each destination. */
    fvm_detail::vector<Link> links_;     /* Forward and backward rel32 fixups. */
    size_t budget_offset_;            /* Transfer offset for an entry-dependent reservation. */
    size_t inline_offset_;            /* Transfer offset for callee work, or NoRegisterValue. */
    size_t stride_;                   /* Transfer cell width in bytes. */
    fvm_detail::vector<size_t> marked_flags_; /* Last one-based block emitting each scratch flag. */
};

/* EN: Collect index guard branches and bind them to normal writeback or an exact ABC exit.
 * RU: Собирать отказы проверок индекса и связывать с обычной записью или точным выходом ABC. */
class IndexExits
{
public:
    /* EN: Borrow the ordered exit map during assembly.
     * RU: Использовать упорядоченную карту выходов при сборке. */
    explicit IndexExits(const fvm_detail::vector<RegisterIndexExit> &exits);

    /* EN: Associate new guard branches with the exit for instruction, if present.
     * RU: Связать новые переходы с выходом инструкции, если он предусмотрен. */
    void record(size_t instruction);

    /* EN: Emit cold exits after the hot return, reusing writeback at its machine offset.
     * RU: Выпустить холодные выходы после горячего возврата, используя общую запись. */
    void finish(Bytes &bytes, size_t writeback) const;

    fvm_detail::vector<size_t> branches; /* rel32 fixups collected by index instructions. */

private:
    const fvm_detail::vector<RegisterIndexExit> &exits_; /* Ordered IR exit map. */
    fvm_detail::vector<size_t> ends_; /* Guard range end for each recorded exit. */
};

/* EN: Bind intra-callee edges in the mixed AMD64 emitter.
 * RU: Связывать переходы внутри встроенного метода в генераторе AMD64. */
class InlineFlow
{

public:

    /* EN: Prepare native destinations for this loop's inline labels.
     * RU: Подготовить машинные адреса для внутренних меток цикла. */
    InlineFlow(Bytes &bytes, size_t labels, bool bounded = false);


    /* EN: Emit a label, unconditional edge or work debit. Return false for other ops.
     * RU: Выпустить метку, безусловный переход или учёт работы. Для прочих команд вернуть false. */
    bool emit(const RegisterInstruction &ins);


    /* EN: Record a numeric edge, fixing the NaN outcome independently of its ordered result.
     * RU: Записать числовой переход, учитывая результат NaN отдельно от обычного сравнения. */
    void branch(const RegisterInlineEdge &edge, const PredicateJumps &jumps);


    /* EN: Resolve all targets after emitting the entire body.
     * RU: Разрешить адреса после генерации всего тела. */
    void finish();


    /* EN: Return charged work in RAX. On debit failure return zero through the same epilogue.
     * RU: Вернуть объём работы в RAX. При исчерпании бюджета вернуть ноль через тот же эпилог. */
    void finish_bounded();

private:

    /* EN: Pending jump location and destination. / RU: Место перехода и его назначение. */
    struct Link
    {
        size_t at;    /* rel32 displacement position. */
        size_t label; /* Inline destination ordinal. */
    };

    Bytes &bytes_;                    /* Current mixed leaf emission. */
    fvm_detail::vector<size_t> labels_; /* Native target offsets. */
    bool bounded_;                    /* Check the cumulative debit against RSI. */
    fvm_detail::vector<size_t> failures_; /* Exhausted budget branches. */
    fvm_detail::vector<Link> links_;    /* Pending relocations. */
};


/* EN: Append a pure mixed scalar body. Input is a double cell buffer and a
 * work allowance. SysV returns zero work on a miss, or RAX work and XMM0 Number.
 * RU: Дописать чистое скалярное тело. Входы — ячейки double и объём работы.
 * SysV возвращает ноль при отказе либо работу в RAX и число в XMM0. */
bool emit_bounded_call(const RegisterLoop &loop, Bytes &bytes, size_t &words, size_t available_bytes);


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

/* EN: Convert xmm into eax modulo 2^32. With a proved signed 64-bit
 * bound, the low word of the direct conversion suffices.
 * RU: Преобразовать xmm в eax по модулю 2^32. Если доказан диапазон
 * знакового 64-битного числа, достаточно младшего слова прямого преобразования. */
void to_word(Bytes &bytes, unsigned int xmm, bool bounded);


/* EN: Emit a word operation opcode on r10d and eax, returning the result in eax.
 * RU: Выпустить операцию opcode над r10d и eax, оставляя результат в eax. */
void word_arithmetic(Bytes &bytes, RegisterOpcode opcode);


/* EN: Shift eax by count (0 to 31) or by cl for a negative count.
 * Return false for a non-shift opcode. A zero immediate emits no instruction.
 * RU: Сдвинуть eax на count (0–31) или на значение cl при отрицательном count.
 * Вернуть false для другой операции. При нулевой константе ничего не выпускать. */
bool shift_word(Bytes &bytes, RegisterOpcode opcode, int count = -1, unsigned int target = 0);


/* EN: Emit an operation on eax with an immediate word. Return false for another opcode.
 * RU: Выпустить операцию над eax и константой. Вернуть false для другой операции. */
bool word_literal(Bytes &bytes, RegisterOpcode opcode, uint32_t value, unsigned int target = 0);


/* EN: Emit complement or wrapping negation of eax. Return false for any other opcode.
 * RU: Выпустить дополнение или отрицание eax по модулю. Вернуть false для другой операции. */
bool word_unary(Bytes &bytes, RegisterOpcode opcode, unsigned int target = 0);


/* EN: Emit an operation on proved Int32 values directly into its assigned home.
 * The caller reserves eax and ecx and supplies the transfer cell stride.
 * RU: Выпустить операцию проверенных Int32 прямо в назначенное место результата.
 * Вызывающий резервирует eax и ecx и передаёт шаг ячеек обмена. */
void word_operation(Bytes &bytes, const RegisterInstruction &ins, const Location *values, size_t stride);


/* EN: Read or write an indexed Number in cell. Return the guard failure offset.
 * RU: Выпустить чтение или запись Number по индексу в cell. Вернуть смещение отказа. */
size_t indexed_number(Bytes &bytes, size_t cell, bool store);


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


/* EN: Encode the ModR/M and displacement of a transfer cell at rdi + offset.
 * The caller emits the prefix and opcode, with reg as the ModR/M reg operand.
 * RU: Закодировать ModR/M и смещение ячейки rdi + offset. Вызывающий
 * выпускает префикс и код команды, используя reg как поле reg в ModR/M. */
void frame_cell(Bytes &bytes, unsigned int reg, size_t offset);

/* EN: Emit the completion flag and constant-work back edge after the comparison.
 * RU: Выпустить флаг завершения и обратный переход после сравнения в линейном цикле. */
void linear_back_edge(Bytes &bytes, const RegisterCondition &condition, const PredicateJumps &jumps, size_t start);

/* EN: Debit one iteration from the linear leaf's budget.
 * RU: Вычесть одну итерацию из бюджета линейного цикла. */
void debit_iteration(Bytes &bytes);

/* EN: Apply a nonnegative work immediate to a 64-bit register using the given ModR/M.
 * RU: Списать или начислить работу 64-битному регистру по заданному байту ModR/M. */
void work_immediate(Bytes &bytes, unsigned char operand, uint32_t work);

/* EN: Finish a forward fragment and debit its only passage.
 * RU: Завершить прямой участок и учесть единственный проход. */
void complete_region(Bytes &bytes);

/* EN: Move one machine word between registers or rdi-relative transfer cells.
 * RU: Перенести машинное слово между регистрами или ячейками относительно rdi. */
void move_word(Bytes &bytes, Location target, Location source, size_t stride);


/* EN: Emit an opcode with a register field and a register or transfer-cell
 * operand. Append to bytes using the given stride for transfer-cell offsets.
 * RU: Дописать в bytes команду с полем регистра и регистром либо ячейкой
 * обмена. Вычислить смещение ячейки с указанным шагом stride. */
void word_operand(Bytes &bytes, unsigned int opcode, unsigned int reg, Location operand, size_t stride);


/* EN: Compare signed word operands in their assigned locations. A unary
 * condition tests left against zero. Append the branch and return its offsets.
 * RU: Сравнить знаковые слова в назначенных местах. Унарное условие сравнивает
 * left с нулём. Дописать переход и вернуть смещения. */
PredicateJumps word_condition(Bytes &bytes, const RegisterCondition &condition,
    const Location *values, size_t stride);

/* EN: Assign explicit virtual values to temporaries or growing spill slots.
 * Physical homes may supply reads directly when their value stays unchanged
 * through the last use. Optional lanes selects one physical register bank.
 * RU: Поместить виртуальные значения во временные регистры либо расширяемые слоты.
 * Стабильный до последнего чтения физический локальный регистр можно
 * использовать напрямую. Необязательный lanes выбирает банк регистров. */
void allocate(const RegisterLoop &loop, const unsigned int *temporaries, size_t count,
              const Location *homes, fvm_detail::vector<Location> &values, size_t &words, const unsigned char *lanes = 0,
              unsigned char lane = 0);
}
}
#endif
#endif
