/* Copyright (c) 2026 bhgv
 * EN: Register IR and entry records for verified AVM2 numeric loops.
 * RU: Регистровое представление и точки входа проверенных числовых циклов AVM2.
 */
#ifndef FVM_AVM2_REGISTER_LOOP_HPP
#define FVM_AVM2_REGISTER_LOOP_HPP
#include "../handlers.hpp"
#include <stdint.h>

#if defined(FVM_EXPERIMENTAL_AVM2_REGISTER_LOOPS) && defined(__linux__) && defined(__x86_64__) && !defined(__ILP32__)
#define FVM_AVM2_NATIVE_REGISTER_LOOPS 1 /* The current leaf uses the Linux AMD64 ABI. */

namespace fvm_avm2
{

const size_t NoRegisterValue = static_cast<size_t>(-1);

enum RegisterOpcode
{
    RegisterLiteral, RegisterRead, RegisterWrite,
    RegisterAdd, RegisterSubtract, RegisterMultiply, RegisterAnd, RegisterOr, RegisterXor,
    RegisterSignedWord, RegisterUnsignedWord, RegisterNumberAdd, RegisterNumberSubtract,
    RegisterNumberMultiply, RegisterNumberDivide, RegisterNumberNegate
};

enum RegisterPredicate
{
    RegisterNonzero, RegisterZero, RegisterLess, RegisterLessEqual, RegisterGreater, RegisterGreaterEqual,
    RegisterEqual, RegisterNotEqual
};

/* EN: A numeric branch, or an unconditional edge when left is absent.
 * RU: Числовой переход либо безусловное ребро при отсутствии left. */
struct RegisterCondition
{
    size_t left;               /* Tested scalar, or first comparison operand. */
    size_t right;              /* Second comparison operand, or NoRegisterValue for a truth test. */
    RegisterPredicate predicate;
    bool unordered;           /* Take the branch when a Number comparison is unordered. */
};

/* EN: A stack-neutral basic block with explicit successors.
 * RU: Базовый блок с нейтральным стеком и явными преемниками. */
struct RegisterBlock
{
    size_t end;               /* Exclusive end of this block in the register instruction stream. */
    RegisterCondition condition;
    size_t taken;             /* Target block, zero for the next iteration, or block count for exit. */
    size_t next;              /* Untaken target for a conditional branch. */
    size_t work;              /* Original instructions on this path, including any inlined calls. */
    size_t inline_work;       /* The call instructions charged to callee frames. */
};

/* EN: One operation with explicit virtual registers. Reads and writes also refer to a local home.
 * RU: Операция с явными виртуальными регистрами. Чтение и запись также указывают слот локального значения. */
struct RegisterInstruction
{
    RegisterOpcode opcode;
    size_t output;
    size_t left;
    size_t right;
    size_t home;
    double literal;
};

/* EN: Classify a local used by a loop so entry and exit need only transfer live words.
 * RU: Описать локальное значение, чтобы при входе и выходе переносить только живые слова. */
struct RegisterHome
{
    size_t slot;  /* Local index, or field descriptor index. */
    bool read_before_write;
    bool written;
    bool word; /* A checked Int32 retained in the mixed loop's word lane. */
    bool field;   /* Read and publish a slot of an invariant receiver. */
};

/* EN: A field owned by one exact instance class in the current movie.
 * RU: Поле экземпляра точного класса текущего фильма. */
struct RegisterField
{
    size_t receiver; /* Rooted local holding the invariant receiver. */
    size_t klass;    /* Class checked before the member can be borrowed. */
    size_t slot;     /* Verified ordinal in the per-movie field layout. */
    size_t property; /* Public name needing the native member guard, or NoRegisterValue. */
};

/* EN: A virtual call whose scalar body is present in the register graph.
 * RU: Виртуальный вызов, чьё скалярное тело находится в регистровом графе. */
struct RegisterCall
{
    size_t receiver; /* Rooted local holding the receiver. */
    size_t klass;    /* Exact receiver class used to resolve dispatch. */
    size_t callee;   /* Expected invoked method. */
};

/* EN: A closed loop. Values defined inside the body are numbered densely from zero.
 * RU: Замкнутый цикл. Значения, определённые внутри тела, нумеруются подряд с нуля. */
struct RegisterLoop
{
    fvm_detail::vector<RegisterInstruction> instructions;
    fvm_detail::vector<RegisterHome> homes;
    fvm_detail::vector<RegisterField> fields;
    fvm_detail::vector<RegisterCall> calls;
    fvm_detail::vector<RegisterBlock> blocks; /* Empty for the constant-work linear loop. */
    size_t values;
    RegisterCondition condition; /* Back edge of the constant-work linear loop. */
    bool binary64;   /* Locals and virtual values use Number; word operations convert explicitly. */
    size_t inline_work;  /* Original callee instructions summed over the IR. */
    size_t inline_slots; /* Largest logical callee frame. */
    size_t maximum_work; /* Most guest instructions on any complete path through one iteration. */
};

/* EN: Metadata at one bytecode entry. A zero exit means ordinary native dispatch.
 * RU: Метаданные точки входа байткода. Нулевой выход означает штатную диспетчеризацию. */
struct RegisterLoopGate
{
    size_t exit;
    size_t child;
};

/* EN: Serialized header followed by scalar homes, guarded fields and guarded calls.
 * RU: Заголовок с последующими скалярными ячейками, полями и проверками вызовов. */
struct RegisterLoopHeader
{
    size_t exit;
    size_t maximum_work;
    size_t words;  /* Count of mode-specific transfer cells, including the completion flag. */
    size_t homes;
    bool binary64; /* Eight-byte Number cells instead of four-byte word cells. */
    size_t fields;
    size_t calls;
    size_t inline_work;
    size_t inline_slots;
    bool branching; /* Native argument is a work budget rather than an iteration count. */
};

/* EN: Generate a bounded AMD64 leaf. words includes the completion flag at index zero.
 * RU: Сгенерировать ограниченный блок AMD64. words включает признак завершения в нулевой ячейке. */
bool emit_register_loop(const RegisterLoop &loop, FVM_JitCode &child, size_t &words, size_t available_bytes);

/* EN: Generate the mixed Number/Int32 AMD64 leaf using binary64 transfer cells.
 * RU: Сгенерировать смешанный блок Number/Int32 для AMD64 с ячейками переноса binary64. */
bool emit_number_loop(const RegisterLoop &loop, FVM_JitCode &child, size_t &words, size_t available_bytes);

/* EN: Compile verified backwards branches and assign entry gates within existing JIT budgets.
 * RU: Скомпилировать проверенные обратные переходы и назначить входы в пределах бюджетов JIT. */
void compile_register_loops(const FVM_AVM2Movie &movie, const Method &method, const Instruction *operations,
                            FVM_JitCode &parent,
                            fvm_detail::vector<RegisterLoopGate> &gates, size_t available_actions);

/* EN: Admit exactly representable Int32 inputs without dropping the sign of zero.
 * RU: Допустить точно представимые значения Int32 с учётом знака нуля. */
bool register_word(const FVM_Value &value, int32_t &word);

/* EN: Classify a canonical signed word literal or a guaranteed word result.
 * RU: Определить канонический знаковый литерал либо гарантированный результат Int32. */
bool register_word_result(const RegisterInstruction &instruction);

/* EN: Try a register child and set the native branch predicate to skip its completed body.
 * RU: Попробовать регистровый блок и установить признак перехода за его выполненное тело. */
FVM_Result enter_register_loop(FVM_JitInvocation *frame, unsigned int child);

}
#endif
#endif
