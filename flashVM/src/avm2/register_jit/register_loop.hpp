/* Copyright (c) 2026 bhgv
 * EN: Register IR and entry records for verified AVM2 numeric loops.
 * RU: Регистровое представление и точки входа проверенных числовых циклов AVM2.
 */
#ifndef FVM_AVM2_REGISTER_LOOP_HPP
#define FVM_AVM2_REGISTER_LOOP_HPP
#include "../handlers.hpp"
#include "../math_values.hpp"
#include "register_budget.hpp"
#include "register_leaf_abi.hpp"
#include <stdint.h>

#if defined(FVM_EXPERIMENTAL_AVM2_REGISTER_LOOPS) && defined(__linux__) && defined(__x86_64__) && !defined(__ILP32__)
#define FVM_AVM2_NATIVE_REGISTER_LOOPS 1 /* The current leaf uses the Linux AMD64 ABI. */
#endif

#ifdef FVM_EXPERIMENTAL_AVM2_REGISTER_LOOPS
namespace fvm_avm2
{

const size_t NoRegisterValue = static_cast<size_t>(-1);

enum RegisterOpcode
{
    RegisterLiteral, RegisterRead, RegisterWrite,
    RegisterAdd, RegisterSubtract, RegisterMultiply, RegisterAnd, RegisterOr, RegisterXor,
    RegisterShiftLeft, RegisterShiftRight, RegisterNot, RegisterNegateWord, RegisterSignedWord,
    RegisterShiftUnsigned, RegisterUnsignedWord, RegisterNumberAdd, RegisterNumberSubtract,
    RegisterNumberMultiply, RegisterNumberDivide, RegisterNumberNegate, RegisterMathCall, RegisterAsciiChar,
    RegisterIndexRead, RegisterIndexWrite,
    RegisterSelectedRead, RegisterSelectedWrite,
    RegisterInlineLabel, RegisterInlineJump, RegisterInlineBranch, RegisterInlineDebit,
    RegisterInlineMark, RegisterInlineBudget, RegisterInlineSuspend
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

/* EN: One conditional edge within an inlined method.
 * RU: Условное ребро внутри встроенного метода. */
struct RegisterInlineEdge
{
    RegisterCondition condition; /* Tests virtual values in the current block. */
    size_t target;                /* Label of the taken successor. */
};


/* EN: A stack-neutral basic block with explicit successors.
 * RU: Базовый блок с нейтральным стеком и явными преемниками. */
struct RegisterBlock
{
    size_t end;               /* Exclusive end of this block in the register instruction stream. */
    RegisterCondition condition;
    size_t taken;             /* Target block, zero for the next iteration, or block count for exit. */
    size_t next;              /* Untaken target for a conditional branch. */
    size_t work;              /* Work charged at block entry, including straight-line callees. */
    RegisterWork extra_work;        /* Maximum additional work along embedded branches. */
    size_t inline_work;       /* The call instructions charged to callee frames. */
    size_t boolean_cell;      /* Transfer cell for a materialized predicate, or zero. */
    unsigned int resume_pc;   /* Taken ABC destination of a split predicate, zero for an internal edge. */
    bool resume_jump;         /* The resume edge also executes the adjacent ABC jump. */
    bool inverted;            /* Taken means the stored Boolean is false. */
    bool suspends_call;       /* The block can spend its remaining budget within a callee. */
};

/* EN: A bounded passage that starts at an ABC back-edge target.
 * RU: Ограниченный проход от цели обратного перехода ABC. */
struct RegisterSlice
{
    unsigned int pc; /* ABC position to resume before executing this passage. */
    size_t work;     /* Nonzero at a checkpoint. Fixed passages store their work bound here. */
    bool dynamic;    /* Use the admitted bound shared by dependent passages. */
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

/* EN: Source of a transferred cell. Only visible frame slots and fields are published.
 * RU: Источник переносимой ячейки. Публикуются только видимые слоты кадра и поля. */
enum RegisterSource
{
    LocalSource,      /* Ordinary local or the final stack output. */
    StackSource,      /* Existing Number operand on a restored stack. */
    InlineSource,     /* Numeric local shared by the paths of an inlined frame. */
    InlineReceiverSource, /* [GC:] Root ordinal shared by mutually exclusive inline return paths. */
    NestedSource,     /* Private transfer cell for a materialized callee. */
    FieldSource,      /* Numeric field with one working copy in the region. */
    DirectFieldSource, /* Numeric field that can alias another receiver's field. */
    LengthSource,     /* UTF-16 length of an invariant string. */
    FixedKeySource,   /* Number looked up at loop entry. */
    MovingKeySource,  /* Rooted receiver passed to a typed lookup. */
    StoreKeySource,   /* Rooted mutable Array or Vector with stable storage. */
    IndexAliasSource, /* [GC:] Executed copy of a rooted container parameter into a real local. */
    ReceiverSource,   /* [GC:] One-based ordinal of an invariant root selected by a real local. */
    DenseKeySource,   /* [GC:] Borrowed Vector.<Number> buffer, followed by its length. */
    DenseSizeSource,  /* Unsigned bound in elements for the preceding dense buffer. */
    BooleanSource,    /* Output cell containing a materialized predicate. */
    TrueLocalSource,  /* Numeric local written only by the true arm of the stored condition. */
    FalseLocalSource  /* Numeric local written only by the false arm of the stored condition. */
};


/* EN: Boolean transfer bytes preserve whether a comparison ran.
 * RU: Байты переноса Boolean сохраняют признак исполнения сравнения. */
enum RegisterBoolean
{
    RegisterBooleanUnwritten = 0, /* Transfer cells start with this byte. */
    RegisterBooleanFalse = 1,     /* Executed comparison returned false. */
    RegisterBooleanTrue = 2       /* True comparison or executed numeric write. */
};


/* EN: Classify an actual or synthetic scalar local by its source.
 * RU: Определить обычную или служебную скалярную локальную по её источнику. */
inline bool register_local_home(RegisterSource source)
{
    return source == LocalSource || source == TrueLocalSource || source == FalseLocalSource;
}


/* EN: Classify a local used by a loop so entry and exit need only transfer live words.
 * RU: Описать локальное значение, чтобы при входе и выходе переносить только живые слова. */
struct RegisterHome
{
    size_t slot;  /* Local, field, indexed read offset or NoRegisterValue for an output. */
    bool read_before_write;
    bool written;
    bool word; /* A checked Int32 retained in the mixed loop's word lane. */
    RegisterSource source; /* Interpretation of slot for this entry. */
};

/* EN: One local providing a rooted ASCII string for register indexing.
 * RU: Локальный слот с удерживаемой строкой ASCII для регистрового доступа. */
struct RegisterText
{
    size_t local;
    size_t reads; /* Byte charges for this many charCodeAt evaluations per passage. */
};

/* EN: A field owned by one exact instance class in the current movie.
 * RU: Поле экземпляра точного класса текущего фильма. */
struct RegisterField
{
    size_t receiver; /* Rooted local holding the invariant receiver. */
    size_t klass;    /* Class checked before the member can be borrowed. */
    size_t slot;     /* Verified ordinal in the per-movie field layout. */
    size_t home;     /* Register home for the same field on this receiver. */
};


/* [GC:] EN: One guarded field address for a selected receiver. All roots stay in the activation.
 * RU: Один проверенный адрес поля выбранного получателя. Все корни остаются в кадре. */
struct RegisterFieldChoice
{
    size_t root; /* Actual local ordinal, also used to encode the selector. */
    size_t home; /* DirectFieldSource containing the borrowed address in this passage. */
};


/* EN: Consecutive field alternatives for one machine read or write.
 * RU: Последовательные варианты поля для одного машинного чтения или записи. */
struct RegisterFieldSelection
{
    size_t first;
    size_t count;
};


/* EN: One public-name or positional use validated against the actual class.
 * RU: Именованный или позиционный доступ, проверяемый для фактического класса. */
enum RegisterFieldAccess
{
    RegisterSlotAccess,  /* Operand holds the ABC slot ID. */
    RegisterFieldRead,   /* Operand holds the property descriptor index. */
    RegisterFieldWrite   /* Operand holds the property descriptor index. */
};


/* EN: Track a unique original access for its entry check.
 * RU: Хранить уникальный исходный доступ для проверки на входе. */
struct RegisterFieldUse
{
    size_t field;               /* Field descriptor index. */
    size_t operand;             /* Slot ID or property index according to access. */
    size_t lexical;             /* Class used for visibility and positional resolution. */
    RegisterFieldAccess access; /* Original access form. */


    /* EN: Share the same proof across repeated uses in one compiled region.
     * RU: Использовать общую проверку для повторных обращений в одном участке. */
    bool operator==(const RegisterFieldUse &other) const
    {
        return field == other.field && operand == other.operand && lexical == other.lexical &&
            access == other.access;
    }
};

/* EN: A virtual call whose scalar body is present in the register graph.
 * RU: Виртуальный вызов, чьё скалярное тело находится в регистровом графе. */
struct RegisterCall
{
    size_t receiver; /* Rooted local holding the receiver. */
    size_t klass;    /* Exact receiver class used to resolve dispatch. */
    size_t callee;   /* Expected invoked method. */
    size_t property; /* Public property that resolved to this method. */
    size_t lexical;  /* Caller's declaring scope. */
    bool getter;     /* ReadMember invokes a getter rather than fetching a method closure. */


    /* EN: Share one admission guard for identical dispatches. / RU: Объединить одинаковые проверки вызова. */
    bool operator==(const RegisterCall &other) const
    {
        return receiver == other.receiver && klass == other.klass && callee == other.callee &&
            property == other.property && lexical == other.lexical && getter == other.getter;
    }
};

/* EN: A coercion that must preserve a reference borrowed from a real local.
 * RU: Приведение, которое должно сохранить ссылку из реального локального слота. */
struct RegisterBorrow
{
    size_t local; /* Rooted local providing the reference. */
    Type type;    /* Supported source-preserving target type. */
    size_t klass; /* Declaring class for an authored reference type. */
};


/* EN: IR interval whose incoming values must remain live over a native back edge.
 * RU: Интервал, входные значения которого должны жить до машинного обратного перехода. */
struct RegisterInlineCycle
{
    size_t first;
    size_t back_edge;
};

/* EN: Exact fallback to a rooted ABC boundary after an index guard fails.
 * RU: Точный возврат к границе ABC с сохранёнными корнями при отказе проверки индекса. */
struct RegisterIndexExit
{
    size_t instruction; /* Checked access in the machine instruction stream. */
    size_t pc;          /* Stack-neutral ABC boundary shared by accesses in one expression. */
    size_t refund;      /* Guest instructions from pc to the end of its block. */
    size_t calls;       /* Cumulative straight calls at lowering, then unexecuted call work to refund. */
};


/* [GC:] EN: One local or operand to restore from a suspended inline call.
 * RU: Одна локальная или операнд для восстановления остановленного вызова. */
struct RegisterNestedValue
{
    size_t cell; /* One-based Number cell, or zero. */
    size_t root; /* Rooted caller local, or NoRegisterValue. Both absent denotes undefined. */
    bool selector; /* Cell contains the one-based ordinal of a rooted caller local. */
};


/* EN: Resume the callee at pc and the caller at next after its return.
 * RU: Продолжить вызываемый метод с pc, а вызывающий с next после возврата. */
struct RegisterNestedExit
{
    size_t method;        /* Callee in the verified movie. */
    size_t pc;            /* Callee ABC instruction at the checkpoint or after its active call. */
    size_t next;          /* Caller ABC instruction following the call. */
    size_t refund;        /* Precharged caller operations following the call. */
    size_t refund_calls;  /* Precharged inline work for calls following this one. */
    size_t work_cell;     /* Cell containing this activation's executed ABC instructions. */
    size_t locals;        /* Start of the callee locals, its stack, then caller operands. */
    size_t stack;         /* Callee operands already live at its resume PC. */
    size_t operands;      /* Caller operands beneath the receiver and arguments. */
    size_t parent;        /* Suspended parent descriptor, or NoRegisterValue. */
    size_t refund_frame;  /* Unexecuted block suffix for a parent, or total across parents at the exit. */
    bool discard;        /* A void call discards the restored result. */
    bool at_header;      /* A counted loop header can try an existing native entry. */
};


/* EN: Numeric IR, shared homes and control edges for one native region.
 * RU: Числовое представление, общие слоты и переходы машинного участка. */
struct RegisterLoop
{
    fvm_detail::vector<RegisterInstruction> instructions;
    fvm_detail::vector<RegisterHome> homes;
    fvm_detail::vector<RegisterField> fields; /* The field homes borrowed for this region. */
    fvm_detail::vector<RegisterFieldUse> field_uses; /* Original access sites for inherited layouts. */
    fvm_detail::vector<RegisterFieldChoice> field_choices; /* Checked sources for selected fields. */
    fvm_detail::vector<RegisterFieldSelection> field_selections;
    fvm_detail::vector<RegisterCall> calls;
    fvm_detail::vector<RegisterBlock> blocks; /* Empty for the constant-work linear loop. */
    fvm_detail::vector<RegisterText> texts;   /* Invariant string locals passed as prepared views. */
    size_t values;
    fvm_detail::vector<unsigned int> write_predicates; /* Per-home Boolean write guards for explicit branches. */
    RegisterCondition condition; /* Back edge of the constant-work linear loop. */
    bool binary64;   /* Locals and virtual values use Number; word operations convert explicitly. */
    size_t inline_work;   /* Callee instructions charged by the outer blocks. */
    RegisterWork routed_work; /* Work of routed calls within the block being lowered. */
    size_t inline_labels; /* Number of local branch labels in the register instructions. */
    fvm_detail::vector<RegisterInlineEdge> inline_edges; /* Condition and target for each internal edge. */
    fvm_detail::vector<RegisterInlineCycle> inline_cycles;
    fvm_detail::vector<RegisterBorrow> borrows; /* Entry checks for borrowed arguments and results. */
    size_t inline_bytes; /* Largest simultaneous footprint of elided frames. */
    size_t inline_depth; /* Deepest chain of elided frames. */
    RegisterWork maximum_work; /* Work reservation for one complete iteration. */
    fvm_detail::vector<RegisterCountRange> count_ranges; /* Invariant endpoints read during admission. */
    fvm_detail::vector<RegisterWorkExpression> work_expressions; /* Dynamic work graph in evaluation order. */
    fvm_detail::vector<RegisterIndexExit> index_exits; /* Ordered in-region fallback points. */
    fvm_detail::vector<RegisterNestedExit> nested_exits;
    fvm_detail::vector<RegisterNestedValue> nested_locals;
    bool indexed;        /* Uses guarded numeric indexing. */
    bool once;           /* A forward fragment without an internal back edge. */
    bool returns;        /* Every reachable exit returns from the current method. */
    bool sliced;         /* Back edges check work and may resume at an ABC target. */
    bool bounded_calls;  /* Pure inlined frames abort if the native debit exceeds the reservation. */
    fvm_detail::vector<RegisterSlice> slices; /* One optional checkpoint per block. */
    size_t return_cell;  /* One-based result cell, or zero for an undefined return. */
    size_t result_count; /* Number of consecutive scalar outputs of a bounded call chain. */
    MathUnary unary;     /* Optional pure C ABI Number kernel taking one argument. */
    MathBinary binary;   /* Optional pure C ABI Number kernel taking two arguments. */
};

/* EN: Metadata at one bytecode entry. A zero exit means ordinary native dispatch.
 * RU: Метаданные точки входа байткода. Нулевой выход означает штатную диспетчеризацию. */
struct RegisterLoopGate
{
    size_t exit;
    size_t child;
    size_t resumes; /* Count of ABC resume targets at the end of the child metadata. */
};


/* [GC:] EN: A specialized leaf narrows an invariant rooted local at entry.
 * RU: Специализированный участок уточняет класс неизменяемого корня на входе. */
struct RegisterClassChoice
{
    size_t local;
    size_t klass;
};


/* EN: Exact receiver classes for one speculative version of the same entry.
 * RU: Точные классы получателей одного варианта того же машинного входа. */
struct RegisterClassVersion
{
    RegisterClassChoice receivers[2]; /* Checked together before the leaf runs. */
    size_t count;                   /* Zero for the general version. */
};

/* EN: Serialized header followed by scalar homes, guarded fields and guarded calls.
 * RU: Заголовок с последующими скалярными ячейками, полями и проверками вызовов. */
struct RegisterLoopHeader
{
    size_t exit;
    RegisterWork maximum_work;
    size_t words;  /* Count of mode-specific transfer cells, including the completion flag. */
    size_t homes;
    bool binary64; /* Eight-byte Number cells instead of four-byte word cells. */
    size_t fields;     /* Count of field records. */
    size_t field_uses; /* Count of field access records following the field records. */
    size_t calls;      /* Count of virtual method guards. */
    size_t inline_work;
    size_t inline_bytes; /* Simultaneous bytes of inlined frames. */
    size_t inline_depth; /* Number of nested inlined frames on the deepest path. */
    size_t borrows;      /* Count of coercion guards after the calls. */
    bool branching; /* Native argument is a work budget rather than an iteration count. */
    bool once;      /* Execute only one forward passage. */
    bool math;      /* Validate and consume the Math receiver at the top of the incoming stack. */
    bool deferred_calls; /* Validate pure forward calls before publishing the transfer cells. */
    bool returns;        /* Publish the result instead of restoring the caller's locals. */
    size_t return_cell;  /* One-based numeric result cell, or zero for an undefined return. */
    size_t texts;   /* Number of ASCII descriptors after the field and call records. */
    bool inline_cycles; /* A whole iteration can contain a repeated inlined body. */
    size_t count_ranges; /* Number of dynamic count ranges following the text descriptors. */
    size_t work_expressions; /* Number of reservation expressions following the ranges. */
    unsigned int first_mark; /* First one-based debugline index in the region, zero if absent. */
    unsigned int last_mark;  /* Inclusive final mark, excluding the continuation. */
    bool indexed;            /* Indexed helpers can initialize owner-local lookup state. */
    unsigned int publication_offset; /* Byte offset of the exit publication map. */
    unsigned int publications; /* Number of written, externally visible homes in the map. */
    bool sliced;               /* A partial passage restores executed locals before dispatch resumes. */
    unsigned int draw;         /* Optional numeric successor on a complete unobserved exit. */
    bool forward_calls;        /* Pure caller graph with native-call and polling guards. */
    bool root_writes;           /* A passage may publish a reference copy to the activation. */
    RegisterClassVersion specialization;
    unsigned int nested_offset; /* Offset of exits followed by their local maps. */
    unsigned int nested_exits;
};

/* EN: Fold AVM2 literal word operands before assigning machine locations in loop.
 * RU: Свернуть литеральные операнды целочисленных операций до размещения регистров loop. */
void fold_word_literals(RegisterLoop &loop);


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
                            fvm_detail::vector<RegisterLoopGate> &gates, size_t &available_actions);

/* EN: Compile forward scalar fragments between control entries and incompatible guest instructions.
 * RU: Скомпилировать прямые скалярные участки между входами управления и неподдерживаемыми командами. */
void compile_register_regions(const FVM_AVM2Movie &movie, const Method &method, const Instruction *operations,
                              FVM_JitCode &parent, fvm_detail::vector<RegisterLoopGate> &gates, size_t &available_actions);

/* EN: Identify methods for which a forward region is worth looking for.
 * RU: Определить методы, в которых может быть полезен прямой регистровый участок. */
bool register_region_candidate(const FVM_AVM2Movie &movie, const Instruction &ins);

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
