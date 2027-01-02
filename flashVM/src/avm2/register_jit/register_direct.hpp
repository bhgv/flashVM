/* Copyright (c) 2027 bhgv
 * EN: Stack-free local transfers and typed drawing calls in AVM2 x64 call plans.
 * RU: Локальные пересылки и типизированное рисование без стека операндов в плане AVM2 x64.
 */
#ifndef FVM_AVM2_REGISTER_DIRECT_HPP
#define FVM_AVM2_REGISTER_DIRECT_HPP
#include "register_loop.hpp"
#include "../graphics_numeric.hpp"
#include "register_direct_constants.h"

#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
#include "register_invoke_bounded.hpp"
namespace fvm_avm2
{


/* EN: One straight run of local transfers or one call with its optional consumer.
 * RU: Линейная цепочка локальных пересылок либо вызов с возможным потребителем. */
struct RegisterDirectSite
{
    size_t first;                  /* First load and ordinary fallback PC. */
    size_t call;                   /* Verified property call or zero for local transfers. */
    size_t exit;                   /* Fallthrough after consuming the result. */
    size_t branch;                 /* Optional second continuation, zero when absent. */
    unsigned int leaf;             /* Draw descriptor offset or local predicate flags. */
    fvm_pen::Operation pen;        /* Numeric Graphics operation or None for pane calls and moves. */
    unsigned int arguments;        /* One plus the numeric argument descriptor offset, or zero. */
    unsigned int argument_resume;  /* Consumer interval after committed temporary stores. */
    unsigned int argument_stages;  /* Producer continuations in a property chain. */
    unsigned int argument_guards;  /* Additional numeric guard continuations in the chain. */
    unsigned int move_trace_work; /* Work of a local transfer trace crossing a jump, or zero. */


    /* EN: Initialize an ordinary site before attaching any numeric arguments.
     * RU: Инициализировать участок перед подключением числовых аргументов. */
    RegisterDirectSite(size_t start = 0, size_t invoke = 0, size_t end = 0, size_t alternate = 0,
                       unsigned int flags = 0, fvm_pen::Operation operation = fvm_pen::None)
        : first(start), call(invoke), exit(end), branch(alternate), leaf(flags), pen(operation),
          arguments(0), argument_resume(0), argument_stages(0), argument_guards(0), move_trace_work(0)
    {
    }


    /* EN: Identify a computed property operand with its own resume label.
     * RU: Определить вычисленный операнд с отдельной меткой продолжения. */
    bool computed_receiver() const
    {
        return call && (leaf & (FVM_INVOKE_LOCAL | FVM_INVOKE_PLAN | FVM_INVOKE_RECEIVER)) ==
            (FVM_INVOKE_LOCAL | FVM_INVOKE_RECEIVER);
    }


    /* EN: Count the ordinary continuations for all partially completed operations.
     * RU: Посчитать штатные продолжения для частично выполненных операций. */
    size_t routes() const
    {
        const size_t chain_routes = argument_stages + argument_guards + (argument_resume != 0);
        if (!branch)
        {
            return 1 + chain_routes;
        }
        if (call && (leaf & FVM_INVOKE_LOCAL) && (leaf & FVM_INVOKE_TEST))
        {
            return 3;
        }
        if (computed_receiver())
        {
            return (exit == call + 1 ? 2 : 3) + chain_routes;
        }
        return ((!call && (leaf & FVM_READ_LOCAL) && (leaf & (FVM_READ_BRANCH | FVM_READ_EQUAL))) ? 3 : 2) +
            chain_routes;
    }
};


/* EN: Find a terminal return, optionally preceded by Boolean conversion.
 * Return zero when the call has an ordinary continuation.
 * RU: Найти конечный возврат, допускающий предварительное приведение к Boolean.
 * Вернуть ноль при обычном продолжении вызова. */
inline size_t call_return_pc(const Instruction *code, size_t next, size_t length)
{
    if (next + 2 < length || code[length - 1].opcode != ReturnValue)
    {
        return 0;
    }
    if (next == length - 1 ||
        (next + 2 == length && code[next].opcode == Coerce && code[next].index == BooleanType))
    {
        return length - 1;
    }
    return 0;
}


/* EN: Pointer-free descriptor copied from the owning method after its guards pass.
 * RU: Описание без указателей для машинной функции данного метода. */
struct RegisterDrawLeaf
{
    unsigned int first; /* First speculative instruction and fallback PC. */
    unsigned int call;  /* Original call PC for charging and diagnostics. */
    unsigned int pen;   /* Numeric Graphics operation. */
    unsigned int entry; /* Machine code offset inside the shared mapping. */
    unsigned int receiver; /* GetLocal before the optional display property. */
    unsigned int stores; /* Distinct locals that must be published before the call. */
    unsigned int targets[FVM_DRAW_SAVED]; /* Ordered by first assignment. */
};


/* EN: A producer and the numeric argument suffix immediately following it.
 * RU: Источник значения и следующий за ним числовой хвост вызова. */
struct RegisterInvokeDraw
{
    unsigned int first; /* First load, including the outer receiver when present. */
    unsigned int producer; /* Getter or method PC. */
    unsigned int call; /* Drawing PC or zero for a local consumer. */
    unsigned int entry; /* Suffix code offset, or first consumer operand PC for a chain. */
    unsigned int pen; /* Numeric operation. */
    bool receiver; /* The producer supplies the Graphics object itself. */
    bool span; /* Consecutive arguments in the rooted frame. */
    bool scalar; /* Exact callstatic body starts this machine entry. */
    unsigned int numeric; /* One-based metadata offset for a bounded method body, or zero. */
    bool chain; /* A complete expression including multiple calls, with no suffix entry. */
};


/* [GC:] EN: Execute a call plan on frame. Restore operands only on a side exit.
 * RU: Выполнить вызов в frame. Восстановить операнды только при побочном выходе. */
FVM_Result enter_register_invoke(FVM_JitInvocation *frame, unsigned int plan);


/* [GC:] EN: Produce and then consume a computed operand in frame. The plan
 * encodes the producer PC, distance to the consumer and borrowed spans.
 * RU: Вычислить и использовать операнд в frame. План задаёт позицию
 * источника, расстояние до потребителя и диапазоны заимствуемых аргументов. */
FVM_Result enter_register_receiver(FVM_JitInvocation *frame, unsigned int plan);


/* EN: Describe a guarded SSE2 argument leaf and its original ABC operands.
 * RU: Описать проверяемую SSE2-функцию аргументов и исходные операнды ABC. */
struct RegisterCallArguments
{
    unsigned int first; /* Original entry before any effect. */
    unsigned int call; /* Consumer instruction. */
    unsigned int target; /* Receiver load, or first suffix PC for a produced receiver. */
    unsigned int producer; /* Packed computed-receiver plan, zero for an ordinary call. */
    unsigned int entry; /* Machine code offset in the method's shared leaf mapping. */
    unsigned int numeric; /* Bit set for each argument evaluated by the leaf. */
    unsigned int stages; /* Number of trailing property-stage descriptors. */
    unsigned int stores; /* Numeric temporaries published after the leaf succeeds. */
    unsigned int resume; /* First uncommitted consumer instruction after producer stores. */
    unsigned int loads[FVM_INVOKE_SCRATCH]; /* First instruction of each original argument. */
    unsigned int targets[FVM_DRAW_SAVED]; /* Locals assigned by the numeric prefix. */
};


/* EN: A stored property result with its original operand loads and continuation.
 * RU: Сохраняемый результат свойства с исходными загрузками и продолжением. */
struct RegisterPropertyStage
{
    unsigned int first; /* First load preceding the property instruction. */
    unsigned int call; /* Original property PC. Resume at call + 1 after an observer. */
    unsigned int operands; /* Scattered, contiguous, or an index into the numeric operands. */
};


/* [GC:] EN: Evaluate guarded arguments and consume them using their ordinary call semantics.
 * RU: Вычислить проверенные аргументы и передать их по штатной семантике вызова. */
FVM_Result enter_register_arguments(FVM_JitInvocation *frame, unsigned int descriptor);


/* [GC:] EN: Private unboxed output. Discard the whole record on a guard miss.
 * RU: Частный буфер чисел без упаковки. При отказе проверки отбросить целиком. */
struct RegisterDrawOutput
{
    double arguments[FVM_GRAPHICS_NUMERIC_SLOTS]; /* Native parameter order. */
    double locals[FVM_DRAW_SAVED]; /* Last value of each written local. */
};

/* [GC:] EN: Enter the ordinary receiver scope directly during native input.
 * RU: При нативном вводе перенести получателя прямо в область видимости. */
FVM_Result enter_register_scope(FVM_JitInvocation *frame, unsigned int unused);


/* EN: Arithmetic prefix and its consumer share one native entry. The scalar
 * plan records the first instruction, final expression start and comparison PC.
 * RU: Арифметика и потребитель используют общий машинный вход. План хранит
 * начало участка и последнего выражения, а также позицию сравнения. */
struct RegisterCompareLeaf
{
    RegisterDrawLeaf values; /* Shared XMM allocation, output indices and code offset. */
    unsigned int exit;       /* Instruction after the branch. */
    unsigned int flags;      /* Form of the comparison and Boolean consumers. */
    unsigned int input;      /* Non-literal local for a null or undefined test. */
};


/* [GC:] EN: Evaluate the machine test at offset in frame's final code block.
 * RU: Выполнить машинную проверку по offset в последнем блоке кода frame. */
FVM_Result enter_register_compare(FVM_JitInvocation *frame, unsigned int offset);


/* [GC:] EN: Apply a guarded local predicate encoded by plan to the rooted frame.
 * RU: Проверить локальный предикат plan на удерживаемом кадре frame. */
FVM_Result enter_register_test(FVM_JitInvocation *frame, unsigned int plan);


/* [GC:] EN: Read a public or named property directly from live locals in frame.
 * Plan identifies the receiver load and optional copy of the result.
 * RU: Читать свойство по имени либо открытому ключу из живых слотов frame.
 * Plan задаёт загрузку получателя и необязательную копию результата. */
FVM_Result enter_register_read(FVM_JitInvocation *frame, unsigned int plan);


/* EN: Match an admitted coercion followed by a local store with a remaining continuation.
 * RU: Найти допустимое приведение перед записью локальной и последующим продолжением. */
inline bool register_typed_store(const Instruction *code, size_t pc, size_t end)
{
    if (pc + 2 >= end || code[pc].opcode != Coerce || code[pc + 1].opcode != SetLocal)
    {
        return false;
    }
    switch (code[pc].index)
    {
    case AnyType: case ObjectType: case ClassInstanceType: case ClassType: case ArrayType: case FunctionType:
    case NumberType: case IntType: case UIntType: case BooleanType: case StringType:
        return true;
    default:
        return false;
    }
}


/* [GC:] EN: Execute the transfer run encoded in span on the calling frame.
 * RU: Выполнить серию пересылок из span на текущем кадре frame. */
FVM_Result enter_register_moves(FVM_JitInvocation *frame, unsigned int span);


/* [GC:] EN: Follow a verified stack-neutral trace of local copies and ABC jumps.
 * RU: Выполнить проверенную трассу копий и переходов ABC без изменения стека. */
FVM_Result enter_register_move_trace(FVM_JitInvocation *frame, unsigned int span);


/* [GC:] EN: Decode call as PC and pen operation. Borrow inputs from frame for a
 * typed callback. A miss leaves all arguments in place for ordinary handlers.
 * RU: Из call получить позицию и код пера. По данным frame вызвать проверенную
 * функцию. При отказе аргументы остаются на месте для обычных обработчиков. */
FVM_Result enter_register_draw(FVM_JitInvocation *frame, unsigned int call);
}
#endif
#endif
