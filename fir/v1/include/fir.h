/* Copyright (c) 2026 bhgv
 * EN: FIR 1.0 data types, source metadata and public C99 toolchain entry points.
 * RU: Типы FIR 1.0, метаданные исходника и публичные точки входа инструментария C99. */
#ifndef FIR_H
#define FIR_H

/* SWO is an octet format. Numeric lowering stores i32 in a normal C int and
 * the object backend writes IEEE binary64 bits; reject incompatible targets. */
#include <limits.h>
#include <float.h>

#if CHAR_BIT != 8 || INT_MAX < 2147483647
#error "FIR requires 8-bit bytes and at least 32-bit int"
#endif
#if FLT_RADIX != 2 || DBL_MANT_DIG != 53 || DBL_MAX_EXP != 1024
#error "FIR SWO requires an IEEE binary64 double target"
#endif

/* Reject known mixed-word-order targets: memcpy into uint64_t would swap words. */
#if defined(__FLOAT_WORD_ORDER__) && defined(__BYTE_ORDER__)
#if __FLOAT_WORD_ORDER__ != __BYTE_ORDER__
#error "FIR SWO requires matching floating/integer word order"
#endif
#endif
#include <stdio.h>
#include <stdint.h>
#include "fir_source_diagnostic.h"


/* C99 compile-time assertion: binary64 payload copying must read exactly 8 bytes. */
typedef char FirDoubleMustBeEightBytes[(sizeof(double) == 8) ? 1 : -1];
#ifdef __cplusplus
extern "C"
{
#endif

/* Initial hard bounds; exceeding them is a diagnostic, never truncation. */
#define FIR_LIMIT 4096
#define FIR_BLOCKS 256
#define FIR_TEXT 256
#define FIR_AS_ARGUMENTS 8 /* Limit for the static FIR source argument lists. */
#define FIR_ABC_PARAMETER_REGISTERS (FIR_AS_ARGUMENTS + 1) /* Fixed AS3 parameters followed by rest. */


/* Optional source provenance; this is not a claim of complete language support. */
typedef enum
{
    FIR_SOURCE_UNSPECIFIED = 0,
    FIR_AS1,
    FIR_AS2,
    FIR_AS3,
    FIR_LIMBO
} FirLanguage;


typedef enum
{
    FIR_SEM_UNSPECIFIED = 0,
    FIR_AVM1_NUMERIC,
    FIR_LIMBO_I32,
    FIR_LIMBO_REAL,  /* Homogeneous real numeric tutorial; no implicit integer conversions. */
    FIR_LIMBO_TABLES,/* Typed big-table profile with explicit conversions. */
    FIR_ABC_PROJECT  /* Separately linked AS3 scripts, functions and documents. */
} FirSemantics;


typedef enum
{
    T_VOID,
    T_I32,
    T_F64,
    T_BOOL,
    T_STRING,
    T_ANY,
    T_CHANNEL,
    T_I64,          /* Exact signed Limbo big. */
    T_TABLE_BIG,    /* Owner reference to a mutable big-valued hybrid table. */
    T_TABLE_SLOT,   /* Checked table/key location, not a native address. */
    T_BIG_RANGE,    /* Half-open big bounds for a sequence slice. */
    T_KEYS,         /* Independent immutable key sequence snapshot. */
    T_TABLE_KEY,    /* Snapshot owner plus checked position, preserving numeric/text identity. */
    T_BOOL_SLOT,    /* Function-local scalar bool cell; no pointer, copy or escape. */
    T_TABLE_RANGE,  /* Captured table owner and absolute exclusive slice bounds. */
    T_STRING_RANGE, /* Captured immutable string and absolute rune bounds. */
    T_BIG_SLOT,     /* Function-local mutable signed-big cell; no copy or escape. */
    T_STRING_CELL,  /* [GC:] Private retained string cell; initialized, noncopyable. */
    T_TABLE_CELL,   /* [GC:] Private retained table-of-big cell; initialized, noncopyable. */
    T_KEYS_CELL,    /* [GC:] Private retained key-sequence cell; initialized, noncopyable. */
    T_KEY_CELL,     /* [GC:] Private retained snapshot-key cell; owner plus scalar position. */
    T_I32_SLOT,     /* Private mutable signed32 frame cell; no copy or escape. */
    T_F64_SLOT,     /* Private mutable binary64 frame cell; no GC pointer or escape. */
    T_AS_ARGS,      /* Compile-time AVM1 argument list. Never a VM value. */
    T_AS_SLOT,      /* Private mutable AS frame cell; no copy or escape. */
    T_ABC_UINT,     /* ABC unsigned integer signature. Values use T_ANY in FIR. */
    T_ABC_CLASS     /* Named ABC reference signature. Values use T_ANY in FIR. */
} FirType;


typedef enum
{
    O_I32,
    O_F64,
    O_BOOL,
    O_STRING,
    O_COPY,
    O_ADD,
    O_SUB,
    O_MUL,
    O_LT,
    O_EQ,
    O_FADD,
    O_FSUB,
    O_FMUL,
    O_FDIV,
    O_ASADD,
    O_NUMBER,
    O_CHANNEL,
    O_RECV,
    O_TRACE,
    O_SEND,
    O_CLOSE,
    O_IF,
    O_JUMP,
    O_RETURN,
    O_I64,               /* Exact big constant. */
    O_TABLE_NEW,         /* Allocate an empty table. */
    O_TABLE_INDEX,       /* Capture table plus numeric/string key without loading. */
    O_TABLE_LOAD,        /* Read a captured location; missing raises. */
    O_TABLE_STORE,       /* Store big at a captured location. */
    O_TABLE_LEN,         /* Contiguous numeric prefix length. */
    O_BIG_RANGE,         /* Construct checked slice bounds. */
    O_TABLE_SLICE,       /* Copy a sequence slice, reindexed from zero. */
    O_TABLE_KEYS,        /* Copy all keys in deterministic order. */
    O_KEYS_LEN,          /* Count every copied key. */
    O_KEYS_AT,           /* Capture one checked immutable snapshot key. */
    O_VALUE_TYPE,        /* Reflect a supported value; snapshot keys report their runtime key kind. */
    O_TO_BIG,            /* Exact explicit conversion from big/text/snapshot key. */
    O_TO_TEXT,           /* Copied explicit conversion from big/text/snapshot key. */
    O_BIG_ADD,           /* Exact modulo-2^64 addition. */
    O_BIG_SUB,           /* Exact modulo-2^64 subtraction. */
    O_BIG_MUL,           /* Exact modulo-2^64 multiplication. */
    O_BIG_NEG,           /* Exact modulo-2^64 unary negation. */
    O_BIG_DIV,           /* Signed truncating division; zero raises, MIN/-1 wraps. */
    O_BIG_MOD,           /* Signed remainder; zero raises, MIN%-1 is zero. */
    O_BIG_AND,           /* Exact full-width bit intersection. */
    O_BIG_OR,            /* Exact full-width bit union. */
    O_BIG_XOR,           /* Exact full-width exclusive-or. */
    O_BIG_NOT,           /* Exact full-width complement. */
    O_BIG_LT,            /* Signed big less-than, returning bool. */
    O_BIG_EQ,            /* Full-width big equality, returning bool. */
    O_TO_INT,            /* Explicit low-32-bit signed int normalization from int/big. */
    O_BIG_SHL,           /* Checked left shift: big value, int count 0..63. */
    O_BIG_SHR,           /* Checked arithmetic right shift: big value, int count 0..63. */
    O_TABLE_COUNT,       /* Number of all numeric and string entries, independently of sequence length. */
    O_TABLE_HAS,         /* Test a captured location without raising for an absent key. */
    O_TABLE_DELETE,      /* Delete a captured location without numeric compaction; bool reports presence. */
    O_BOOL_LOCAL,        /* Define a zero-initialized function-frame bool cell. */
    O_BOOL_STORE,        /* Store a normalized bool in a dominating local cell. */
    O_BOOL_LOAD,         /* Read a local cell into a new immutable bool SSA value. */
    O_STRING_LEN,        /* Count Unicode scalars in a string, returning int. */
    O_STRING_AT,         /* Read one Unicode scalar at an int index, returning int. */
    O_STRING_SLICE,      /* Copy a half-open string range without changing the source. */
    O_I32_DIV,           /* Signed truncating int division; zero raises, MIN/-1 wraps. */
    O_I32_MOD,           /* Signed int remainder; zero raises, MIN%-1 is zero. */
    O_STRING_CONCAT,     /* Concatenate rooted UTF-8 strings; allocates, may throw. */
    O_STRING_EQ,         /* Compare string contents without implicit conversion. */
    O_I32_SHL,           /* Checked int left shift; count 0..31, result wraps to signed32. */
    O_I32_SHR,           /* Checked arithmetic int right shift; count 0..31. */
    O_STRING_LT,         /* Unicode scalar lexicographic ordering without normalization. */
    O_TABLE_RANGE,       /* Capture owner and normalize a range before evaluating RHS. */
    O_TABLE_SPLICE,      /* Transactional resized replacement through a captured range. */
    O_STRING_RANGE,      /* Capture immutable source and normalize rune bounds before RHS. */
    O_STRING_SPLICE,     /* Build an independent resized string from a captured range. */
    O_STRING_CHAR_RANGE, /* Capture one checked rune index as an absolute range. */
    O_RUNE_TEXT,         /* Convert a valid int Unicode scalar to a one-rune string. */
    O_TABLE_LOCK,        /* Retain process ownership across destination/RHS evaluation. */
    O_TABLE_UNLOCK,      /* Release one process-owned retained table level. */
    O_BIG_LOCAL,         /* Create a zero-initialized function-local big cell. */
    O_BIG_LOAD,          /* Read a function-local big cell. */
    O_BIG_STORE,         /* Write a function-local big cell. */
    O_REF_LOCAL,         /* Initialize a typed retained frame cell from its payload. */
    O_REF_LOAD,          /* Retain the current typed payload in a distinct SSA value. */
    O_REF_STORE,         /* Retain replacement before releasing the previous cell payload. */
    O_REF_NIL,           /* Clear a private reference cell; load requires a subsequent definite store. */
    O_AS_GLOBAL_GET,     /* Read a named dynamic AVM1 global; may execute user accessors. */
    O_AS_GLOBAL_SET,     /* Assign a named AVM1 global; never a Dis heap address. */
    O_AS_MEMBER_SET,     /* Set a named member on a captured AS object value. */
    O_I32_AND,           /* Exact signed32 bit intersection; append-only ID. */
    O_I32_OR,            /* Exact signed32 bit union; append-only ID. */
    O_I32_XOR,           /* Exact signed32 exclusive-or; append-only ID. */
    O_BOOL_NOT,          /* Invert one normalized bool; append-only ID. */
    O_BOOL_EQ,           /* Compare two normalized bools; append-only ID. */
    O_F64_EQ,            /* IEEE binary64 equality; unordered is false. */
    O_F64_LT,            /* Ordered binary64 less-than; unordered is false. */
    O_F64_LE,            /* Ordered binary64 less-or-equal; unordered is false. */
    O_I32_LOCAL,         /* Initialize a private signed32 cell to zero. */
    O_I32_STORE,         /* Store one exact signed32 payload in its private cell. */
    O_I32_LOAD,          /* Snapshot one private signed32 payload into SSA. */
    O_F64_LOCAL,         /* Initialize a private binary64 cell to positive zero. */
    O_F64_STORE,         /* Store a binary64 payload without retaining an owner. */
    O_F64_LOAD,          /* Snapshot a binary64 payload into immutable SSA. */
    O_AS_MEMBER_CALL,    /* Call a named method with zero or one argument. */
    O_AS_TO_BOOLEAN,     /* Convert a scalar to AVM1 truthiness. */
    O_AS_ARG,            /* Add a captured scalar at the head of an AVM1 argument list. */
    O_AS_MEMBER_ARGS,    /* Call a named method with a verified static list of arguments. */
    O_AS_MEMBER_GET,     /* Read a member using an evaluated AVM1 key. */
    O_AS_MEMBER_PUT,     /* Store a member using a two-item key/value list. */
    O_AS_LOCAL_SET,      /* Declare a local binding of the current AVM1 activation. */
    O_AS_WORKER,        /* Define an inline AVM1 function in this lexical scope. */
    O_AS_MOD,           /* AVM1 remainder with dynamic Number conversion. */
    O_AS_BITAND,        /* AVM1 signed 32-bit bitwise intersection. */
    O_AS_BITOR,         /* AVM1 signed 32-bit bitwise union. */
    O_AS_BITXOR,        /* AVM1 signed 32-bit bitwise symmetric difference. */
    O_AS_SHL,           /* AVM1 left shift with a masked shift count. */
    O_AS_SHR,           /* AVM1 sign-extending right shift. */
    O_AS_USHR,          /* AVM1 zero-filling right shift yielding a Number. */
    O_AS_CONSTRUCT,     /* Allocate and invoke a captured AVM1 constructor with optional as.args. */
    O_AS_LOCAL,         /* Initialize a private dynamic AVM1 cell. */
    O_AS_STORE,         /* Write an AVM1 scalar to the cell. */
    O_AS_LOAD,          /* Read the current value without coercion. */
    O_AS_LT,
    O_AS_GT,
    O_AS_LE,
    O_AS_GE,
    O_AS_EQ,
    O_AS_STRICT_EQ,
    O_ABC_PARAM,        /* Copy a formal or the rest Array from the ABC call frame. */
    O_ABC_CALL,         /* Call a known package QName with ordered arguments. */
    O_ABC_GET,          /* Read a known document property on this. */
    O_ABC_SET,          /* Write a known document property on this. */
    O_ABC_INVOKE,       /* Call a known document or Graphics method. */
    O_ABC_FUNCTION,     /* Read a linked zero-argument package function. */
    O_ABC_METHOD,       /* Call a Number-returning member on the current document. */
    O_ABC_BOUND,        /* Produce a bound document method for a frame callback. */
    O_ABC_CALL_VOID,    /* Call a package function and discard the result. */
    O_ABC_COERCE,      /* Coerce a value to an exact ABC type. */
    O_ABC_NULLISH,     /* Load a null or undefined literal. */
    O_ABC_AS_TYPE,     /* Return a compatible reference or null. */
    O_ABC_IS_TYPE,     /* Test membership in an exact ABC type. */
    O_ABC_STATIC_GET,  /* Read a trait on an explicitly loaded class. */
    O_ABC_STATIC_SET,  /* Write a trait on an explicitly loaded class. */
    O_ABC_STATIC_CALL, /* Call a class method with a result. */
    O_ABC_STATIC_VOID, /* Call a class method and discard the result. */
    O_ABC_DEBUG_LOCAL, /* Record the source name of an existing AS3 frame cell. */
    O_ABC_IN,          /* Test whether an AS3 receiver exposes a key. */
    O_ABC_INSTANCE_OF, /* Test the prototype chain with an evaluated constructor. */
    O_ABC_IS_TYPE_LATE, /* Test membership in an evaluated AS3 type. */
    O_ABC_AS_TYPE_LATE,    /* Return an unchanged compatible value or null. */
    O_ABC_ARRAY_LITERAL,  /* Build an Array from reversed values and optional elided indices. */
    O_ABC_OBJECT_LITERAL, /* Build an Object from reversed name and value pairs. */
    O_ABC_HASNEXT2,       /* Advance receiver and index in two local cells. */
    O_ABC_NEXTNAME,       /* Read the current property name through the two cells. */
    O_ABC_NEXTVALUE,      /* Read the current property value through the two cells. */
    O_ABC_THROW,          /* Raise an AS3 value and terminate this control-flow path. */
    O_ABC_TRY,            /* Enter a protected block with a separate exceptional edge. */
    O_ABC_CATCH,          /* Take the thrown value from the exceptional entry stack. */
    O_ABC_LOCAL_REF,      /* Share an ABC local slot through a live Ref. */
    O_ABC_TYPED_LOCAL_REF /* Capture a local with its declared ABC type. */
} FirOp;

/* Conservative operation effects. Unknown opcodes have every flag set. */
enum
{
    FIR_READS_MEMORY = 1,
    FIR_WRITES_MEMORY = 2,
    FIR_ALLOCATES = 4,
    FIR_MAY_THROW = 8,
    FIR_MAY_CALL_USER = 16,
    FIR_MAY_SUSPEND = 32,
    FIR_ALL_EFFECTS = 63
};


unsigned fir_effects(FirOp op);


/* Operands are symbol-table indices; -1 means absent. Source lines survive
     * optimisation. Strings are UTF-8 bytes without embedded NUL. */
typedef struct
{
    FirOp op;        /* Exact operation: effects and target lowering dispatch on this tag. */
    FirType type;
    int result;      /* SSA result index, or -1 for an instruction without a result. */
    int a, b;        /* Operand value indices; unused operands remain -1. */
    int yes, no;     /* Block-table indices for jump/conditional successors. */
    int block;       /* Containing block-table index used by dominance analysis. */
    int line;        /* Physical source line retained for diagnostics and dumps. */
    int removed;     /* Optimizer tombstone; printers/backends omit this instruction. */
    int32_t integer; /* Signed, fixed-width integer constant payload. */
    int64_t big;     /* Exact signed payload for O_I64, independent of host long width. */
    double real;     /* Floating constant payload; SWO encodes its binary64 bits. */
    char text[FIR_TEXT];
} FirInstruction;

/* Symbol-table entry: printable spelling, defining instruction index and type. */
typedef struct
{
    char name[FIR_TEXT];
    int definition;
    FirType type;
} FirValue;

/* Label entry: forward references are resolved before verification. */
typedef struct
{
    char name[FIR_TEXT];
    int defined;
} FirBlock;


typedef struct
{
    char name[FIR_TEXT]; /* Symbol used by as.worker in this module only. */
    size_t start;        /* Offset into avm1_worker_text. */
    size_t size;         /* Exact UTF-8 byte count, including a final line break. */
} FirAvm1Worker;

#define FIR_AVM1_WORKERS 8U       /* Inline function definitions in one FIR unit. */
#define FIR_AVM1_WORKER_TEXT 65536U /* Combined decoded inline FIR, including debug marks. */
#define FIR_AVM1_CAPTURES 16U     /* Free variables in one detached function. */

typedef struct
{
    FirInstruction instructions[FIR_LIMIT];
    FirValue values[FIR_LIMIT];
    FirBlock blocks[FIR_BLOCKS];
    int count, value_count, block_count, channels;
    FirLanguage source_language;
    FirSemantics source_semantics;
    int avm1_frame; /* Install @main as a root method, otherwise run it at load. */
    int avm1_asinc; /* Wrap the root method for detached OS-thread dispatch. */
    char avm1_method[FIR_TEXT]; /* Optional @name for a different root callback. */
    unsigned avm1_parameter_count; /* Count of ordered AVM1 root method formals. */
    char avm1_parameters[8][FIR_TEXT]; /* @-prefixed root method formal symbols. */
    unsigned avm1_capture_count; /* Count of discovered lexical bindings. */
    char avm1_captures[FIR_AVM1_CAPTURES][FIR_TEXT]; /* @-prefixed free variables. */
    unsigned avm1_worker_count; /* Valid entries in avm1_workers. */
    size_t avm1_worker_bytes;    /* Populated prefix of avm1_worker_text. */
    FirAvm1Worker avm1_workers[FIR_AVM1_WORKERS]; /* Lexically defined functions. */
    unsigned char avm1_worker_text[FIR_AVM1_WORKER_TEXT]; /* Bounded child FIR units. */
    char module[FIR_TEXT];
} FirModule;


/* Point-of-use local ownership proofs, rebuilt after IR/operand/CFG changes.
 * Instruction arrays are indexed by live instruction; frame_local is by SSA
 * value and says nothing about the referenced payload's ownership. No native
 * pointer, runtime shared bit, miniheap allocator or wire metadata is stored. */
typedef struct
{
    int table_owner[FIR_LIMIT]; /* Same-block fresh allocation identity, -1 unknown. */
    int64_t numeric_key[FIR_LIMIT]; /* Captured nonnegative constant key if absolute_key. */
    unsigned char absolute_key[FIR_LIMIT]; /* Numeric key is stable across length changes. */
    unsigned char private_table[FIR_LIMIT]; /* Referent private BEFORE this instruction only. */
    unsigned char retained_table[FIR_LIMIT]; /* Same-block retained entry covers this use. */
    unsigned char frame_local[FIR_LIMIT]; /* Verified variable home is function-private. */
} FirLocalityFacts;


/* Analyze borrowed VERIFIED module into disjoint caller-owned facts; module is
 * unchanged. Block entries are unknown, local ref-cell snapshots follow stores,
 * opaque calls/publication invalidate existing fresh owners. No callbacks,
 * allocation, waits, runtime tests or global parser state. Facts expire on edits. */
void fir_locality_facts(const FirModule *module, FirLocalityFacts *facts);


/* Successful-evaluation facts for immutable int32/big SSA, never mutable cells.
 * Scratch belongs to the caller; rebuild after changing live definitions or
 * operands. Retiring unused values preserves facts about the retained graph. */
typedef struct
{
    uint32_t zero[FIR_LIMIT]; /* Bits proven zero in every successful result. */
    uint32_t one[FIR_LIMIT];  /* Bits proven one in every successful int32 result. */
    uint64_t big_zero[FIR_LIMIT]; /* Bits proven zero in every successful big result. */
    uint64_t big_one[FIR_LIMIT]; /* Bits proven one in every successful big result. */
} FirIntegerFacts;


/* Analyze borrowed verified module into disjoint caller-owned scratch.
 * Modular add/sub and big negation propagate independent carry facts.
 * Multiplication combines low zero/first-one bits; typed scalar casts preserve
 * truncation/sign-extension facts. Sparse exact one/two-bit factors combine
 * shifts and modular carry facts. Positive power-of-two signed division uses
 * magnitude branches and an intersection for unknown signs. These proofs do not
 * remove producer effects.
 * No allocation, evaluation, callbacks or waits; producers retain their effects. */
void fir_integer_facts(const FirModule *module, FirIntegerFacts *facts);


/* Query fresh facts for a verified int32 value; one means provably nonzero.
 * Unknown/zero returns zero. No ownership or effect contract is changed. */
int fir_integer_nonzero(const FirIntegerFacts *facts, int value);


/* Query fresh facts for a verified big value; one means provably nonzero.
 * Unknown/zero returns zero. Ownership and producer effects remain unchanged. */
int fir_big_nonzero(const FirIntegerFacts *facts, int value);


/* Query fresh facts for an int32 count in [0,width-1], width32/64 only.
 * Unknown/out-of-range returns zero. No producer is evaluated or removed. */
int fir_integer_shift_count(const FirIntegerFacts *facts, int value, unsigned width);

/* All functions return 1 on success and 0 with a diagnostic on failure.
     * The caller owns the module, streams and diagnostic buffer. The generated
     * parser has global state: sequential calls reset state; parsing is not thread-safe. */


/* Read and construct one FIR translation unit from a binary input stream. */
int fir_parse(FILE *input, FirModule *module, char *error, size_t capacity);


/* Reject malformed control flow, invalid SSA uses, duplicate symbol spellings and incompatible types. */
int fir_verify(FirModule *module, char *error, size_t capacity);


/* Verify caller-owned IR and reject cyclic CFG. No module mutation, allocation or parser state.
 * Returns 1 for a verified DAG, 0 with an optional bounded diagnostic otherwise. */
int fir_acyclic(FirModule *module, char *error, size_t capacity);


/* Print canonical, reparsable FIR text; keep diagnostic line annotations. */
int fir_print(FILE *output, const FirModule *module);


/* Apply conservative rewrites in place and verify the result. */
int fir_optimise(FirModule *module, char *error, size_t capacity);


/* Compile verified FIR into a versioned SWO1 object, never a SWF container. */
int fir_object(FILE *output, FirModule *module, char *error, size_t capacity);


/* EN: Like fir_object; interpret private View marks using a nonzero source unit ID.
 * RU: Как fir_object, с метками исходника View и ненулевым номером единицы компиляции. */
int fir_object_debug(FILE *, FirModule *, unsigned source_unit, char *, size_t);


/* Emit verified i32/bool/f64/i64 CFG or the supported acyclic big-table CFG as NC64 Dis.
 * Streams/module/error are caller-owned; emission needs no SDK/runtime. Coverage errors write nothing.
 * N trace values occupy the first N eight-byte cells; the next N cells mark executed slots as 0/1.
 * Numeric slots retain their latest value if revisited. Table images import the checked hosted Bigtable
 * ABI and carry precise frame/data GC maps; the scalar CFG path has no imports. No public exports or SBL.
 * This is experimental NC64 magic 819264, not classic Dis or complete Limbo module ABI support. */
int fir_dis(FILE *output, FirModule *module, char *error, size_t capacity);


/* Optional caller-owned temporary stream; honors TMPDIR on POSIX. */
FILE *fir_temporary(void);

/* EN: Set the calling thread's optional scratch-stream factory and return the
 * previous one. The caller must restore it when the build ends.
 * RU: Установить фабрику временных потоков вызывающего потока и вернуть
 * предыдущую. По завершении сборки вызывающий восстанавливает её. */
typedef FILE *(*FirTemporaryFactory)(void);
FirTemporaryFactory fir_temporary_factory(FirTemporaryFactory);

/* Non-console entry points; caller owns every stream and diagnostic buffer.
     * Parser calls must be serialized; sequential calls reset state after errors. */


typedef enum
{
    FIR_CHECK,
    FIR_PRINT,
    FIR_OPT,
    FIR_OBJECT,
    FIR_DIS, /* Link the verified NC64 scalar or table/string profile. */
    FIR_ABC  /* Emit a verified AVM2 script. */
} FirTask;


typedef int (*FirSnapshot)(void *user, const char *phase, const FirModule *module);


typedef struct
{
    int optimise;
    FirSnapshot snapshot;
    void *user;
} FirRunOptions;


/* Additive source API: diagnostic may be NULL, cleared on every call.
     * No borrowed source/error/stream pointer survives return. Parser calls must
     * be serialized, including calls through the legacy wrapper below. */
int fir_source_ex(FILE *, FILE *, FirLanguage, const char *module_name, char *, size_t, FirSourceDiagnostic *);


/* Compile with an optional FIRDBG1 source snapshot/value/binding sidecar.
     * This maps unoptimized FIR SSA identities, not final SWF/Dis/native PCs.
     * Streams are caller-owned/disjoint. Rejected translation writes neither;
     * final copy failures can leave prefixes and are not a two-file transaction. */
int fir_source_debug(
    FILE *, FILE *, FirLanguage, const char *module_name, char *, size_t, FirSourceDiagnostic *, FILE *debug_output);


int fir_source(FILE *, FILE *, FirLanguage, const char *module_name, char *, size_t);


int fir_run(FirTask, FILE *, FILE *, const FirRunOptions *, char *, size_t);
#ifdef __cplusplus
}
#endif
#endif
