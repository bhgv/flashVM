/* Copyright (c) 2026 bhgv
 * EN: Shared state for lowering the Coco/R tree to an NC64 module.
 * RU: Состояние трансляции дерева Coco/R в модуль NC64. */
#ifndef LIMBO_DIS_INTERNAL_H
#define LIMBO_DIS_INTERNAL_H
#include "frontend.h"

enum
{
    NAME_LIMIT = 128,        /* Maximum stored identifier length in bytes. */
    SOURCE_LIMIT = 128,      /* Number of distinct included files. */
    MODULE_LIMIT = 128,      /* Number of visible module declarations. */
    FUNCTION_LIMIT = 128,    /* Number of definitions in one compilation unit. */
    FORMAL_LIMIT = 16,       /* Fixed argument or flat tuple arity. */
    RECORD_LIMIT = 128,      /* Maximum fields in an ADT layout. */
    TYPE_LIMIT = 256,        /* Number of derived types in one compilation unit. */
    LOCAL_LIMIT = 256,       /* Named slots, including parameters, per function. */
    INSTRUCTION_LIMIT = 32768, /* Instructions in the resulting module. */
    DATA_LIMIT = 4096,       /* Literal and nil slots in module data. */
    FRAME_LIMIT = 8192,      /* Maximum byte extent of one native frame. */
    IMPORT_LIMIT = 256,     /* Runtime imports across loaded interfaces. */
    CELL = 8,               /* NC64 module data and pointer cell width. */
    RETURN_SLOT = 32,       /* Address passed by caller for non-void results. */
    ARGUMENT_START = 64     /* First formal argument after frame control and scratch. */
};

typedef struct
{
    const LimboTree *tree; /* Borrowed owner of the source and syntax nodes. */
    LimboNode node;       /* Copy of the node view, with NULL kind for absence. */
} Site;

typedef struct
{
    const char *text; /* Borrowed token start within a source snapshot. */
    size_t size;     /* Token length in UTF-8 bytes. */
} Token;

typedef struct
{
    const char *text; /* Borrowed source snapshot. */
    size_t at;       /* Next byte to scan, possibly trivia. */
    size_t end;      /* Exclusive bound. */
} Cursor;

typedef enum
{
    T_VOID = 'n',    /* No transported result. */
    T_BYTE = 'b',    /* Unsigned octet. */
    T_INT = 'i',     /* Hosted Limbo int stored in a native word. */
    T_BIG = 'B',     /* Signed 64-bit Limbo big. */
    T_REAL = 'r',    /* Binary64 real. */
    T_STRING = 's',  /* UTF-8/Unicode String managed by Dis. */
    T_ARRAY = 'A',   /* Traced Array, with an element descriptor. */
    T_VARIANT = 'p', /* Concrete layout of a group of pick tags. */
    T_ADT = 'a',     /* Nonrecursive field-bearing ADT value. */
    T_REF = 'R',     /* Traced reference to a declared ADT. */
    T_CHAN = 'C',    /* Typed managed channel. */
    T_LIST = 'L',   /* Traced list with a declared element type. */
    T_TUPLE = 't',   /* Flat value composed of individually laid-out fields. */
    T_MODULE = 'm',  /* Traced, typed module instance. */
    T_NIL = 'N'      /* Untyped nil until assigned or compared. */
} TypeKind;

typedef struct Type Type;
typedef struct Module Module;

typedef struct
{
    Token name;            /* Declared tag spelling. */
    Site site;             /* Tag declaration in the original source. */
    const Type *layout;     /* Concrete layout shared by aliases in the arm. */
} PickTag;

struct Type
{
    TypeKind kind;                  /* Signature byte and semantic discriminator. */
    unsigned size;                 /* Native byte extent. */
    unsigned align;                /* Native alignment. */
    int pointer;                   /* This type is one traced cell. */
    const Type *element;           /* Element for an array or pointee for a ref. */
    Module *module;                /* Interface of an instance or ADT's owner. */
    Token name;                    /* Borrowed declared ADT name. */
    Token field_names[RECORD_LIMIT]; /* Borrowed declared ADT field names. */
    unsigned count;                /* Number of fields in a tuple. */
    const Type *fields[RECORD_LIMIT]; /* Borrowed interned types in layout order. */
    unsigned offsets[RECORD_LIMIT]; /* Byte offsets of record fields. */
    unsigned descriptor;           /* Element descriptor ID when used by newa. */
    const Type *parent;             /* Tagged base for a concrete alternative. */
    PickTag tags[RECORD_LIMIT];     /* Ordered tags on a tagged ADT base. */
    unsigned tag_count;            /* Number of declared tags, including aliases. */
    Site declaration;              /* ADT declaration for debug symbols. */
    int complete;                  /* ADT layout completed, rather than in progress. */
};

typedef struct
{
    const Type *type; /* Borrowed interned type, NULL after a diagnostic. */
    int mode;         /* NC64 addressing mode. */
    int offset;       /* Immediate value, direct offset or indirect base. */
    int extra;        /* Second offset for indirect mode. */
} Value;

typedef struct
{
    Value slot;  /* Address of the destination value or string. */
    Value index; /* Rune or slice start for a subscript store, otherwise untyped. */
    int slice;   /* Store array elements starting at index. */
} Place;

typedef enum
{
    MP = 0,          /* Module data offset. */
    FP = 1,          /* Frame offset. */
    IMMEDIATE = 2,   /* Signed inline Dis operand. */
    ABSENT = 3,      /* No operand. */
    INDIRECT_MP = 4, /* Pointer in module data plus an offset. */
    INDIRECT_FP = 5  /* Pointer in a frame plus an offset. */
} AddressMode;

typedef enum
{
    ALT    =   1, /* Wait for one of the prepared channel operations. */
    NBALT  =   2, /* Select a ready operation or the wildcard immediately. */
    CALL   =   4, /* Invoke a prepared local frame. */
    FRAME  =   5, /* Allocate a local frame. */
    SPAWN  =   6, /* Start a local Dis process. */
    LOAD   =   8, /* Load by path with a typed import table index. */
    MCALL  =   9, /* Invoke a prepared module frame. */
    MSPAWN =  10, /* Start an imported Dis process. */
    MFRAME =  11, /* Allocate the frame described by an imported function. */
    RET    =  12, /* Return to the caller. */
    JMP    =  13, /* Branch to an instruction PC. */
    EXIT   =  15, /* Exit the current Dis program. */
    NEWCB  =  18, /* Allocate a byte channel. */
    NEWCW  =  19, /* Allocate an int channel. */
    NEWCF  =  20, /* Allocate a real channel. */
    NEWCP  =  21, /* Allocate a pointer channel. */
    NEWCMP =  23, /* Allocate a channel with a mapped payload. */
    SEND   =  24, /* Send a value from a rooted frame slot. */
    RECV   =  25, /* Receive a value into a frame slot. */
    LEA    =  39, /* Take the address of an operand. */
    INDX   =  40, /* Resolve an element through its array descriptor. */
    MOVP   =  41, /* Retain a source reference and release the replaced reference. */
    MOVB   =  44, /* Copy one byte slot. */
    MOVW   =  45, /* Copy one int slot. */
    MOVF   =  46, /* Copy one real slot. */
    CVTBW  =  47, /* Convert byte to int. */
    CVTWB  =  48, /* Convert int to byte. */
    CVTFW  =  49, /* Convert real to int. */
    CVTWF  =  50, /* Convert int to real. */
    CVTCA  =  51, /* Convert string to byte array. */
    CVTAC  =  52, /* Convert byte array to string. */
    CVTWC  =  53, /* Convert int to string. */
    CVTCW  =  54, /* Convert string to int. */
    CVTFC  =  55, /* Convert real to string. */
    CVTCF  =  56, /* Convert string to real. */
    ADDB   =  57, /* Add byte operands. */
    ADDW   =  58, /* Add int operands. */
    ADDF   =  59, /* Add real operands. */
    SUBB   =  60, /* Subtract byte operands. */
    SUBW   =  61, /* Subtract int operands. */
    SUBF   =  62, /* Subtract real operands. */
    MULB   =  63, /* Multiply byte operands. */
    MULW   =  64, /* Multiply int operands. */
    MULF   =  65, /* Multiply real operands. */
    DIVB   =  66, /* Divide byte operands. */
    DIVW   =  67, /* Divide int operands. */
    DIVF   =  68, /* Divide real operands. */
    MODW   =  69, /* Remainder on int operands. */
    MODB   =  70, /* Remainder on byte operands. */
    ANDB   =  71, /* Bitwise AND on byte operands. */
    ANDW   =  72, /* Intersect native-word bits. */
    ORB    =  73, /* Bitwise OR on byte operands. */
    ORW    =  74, /* Union native-word bits. */
    XORB   =  75, /* Bitwise XOR on byte operands. */
    XORW   =  76, /* XOR native-word bits. */
    SHLB   =  77, /* Shift left on byte operands. */
    SHLW   =  78, /* Shift left on int operands. */
    SHRB   =  79, /* Shift right on byte operands. */
    SHRW   =  80, /* Shift right on int operands. */
    INSC   =  81, /* Replace or append a string rune. */
    INDC   =  82, /* Read a string rune. */
    ADDC   =  83, /* Concatenate rooted strings. */
    LENC   =  84, /* Get a string rune count. */
    LENA   =  85, /* Get an array length. */
    BEQB   =  87, /* Branch on equality of byte operands. */
    BNEB   =  88, /* Branch on inequality of byte operands. */
    BLTB   =  89, /* Branch on ordered less-than for byte operands. */
    BLEB   =  90, /* Branch on ordered less-or-equal for byte operands. */
    BGTB   =  91, /* Branch on ordered greater-than for byte operands. */
    BGEB   =  92, /* Branch on ordered greater-or-equal for byte operands. */
    BEQW   =  93, /* Branch on equality of int operands. */
    BNEW   =  94, /* Branch on inequality of int operands. */
    BLTW   =  95, /* Branch on ordered less-than for int operands. */
    BLEW   =  96, /* Branch on ordered less-or-equal for int operands. */
    BGTW   =  97, /* Branch on ordered greater-than for int operands. */
    BGEW   =  98, /* Branch on ordered greater-or-equal for int operands. */
    BEQF   =  99, /* Branch on equality of real operands. */
    BNEF   = 100, /* Branch on inequality of real operands. */
    BLTF   = 101, /* Branch on ordered less-than for real operands. */
    BLEF   = 102, /* Branch on ordered less-or-equal for real operands. */
    BGTF   = 103, /* Branch on ordered greater-than for real operands. */
    BGEF   = 104, /* Branch on ordered greater-or-equal for real operands. */
    BEQC   = 105, /* Branch on equality of string operands. */
    BNEC   = 106, /* Branch on inequality of string operands. */
    BLTC   = 107, /* Branch on ordered less-than for string operands. */
    BLEC   = 108, /* Branch on ordered less-or-equal for string operands. */
    BGTC   = 109, /* Branch on ordered greater-than for string operands. */
    BGEC   = 110, /* Branch on ordered greater-or-equal for string operands. */
    SLICEA = 111, /* Replace an array slot with a slice view. */
    SLICELA = 112, /* Copy array elements into a destination starting at a word index. */
    SLICEC = 113, /* Replace a string slot with its rune slice. */
    NEGF   = 117, /* Negate binary64, including a signed zero. */
    MOVL   = 118, /* Copy one big slot. */
    ADDL   = 119, /* Add big operands. */
    SUBL   = 120, /* Subtract big operands. */
    DIVL   = 121, /* Divide big operands. */
    MODL   = 122, /* Remainder on big operands. */
    MULL   = 123, /* Multiply big operands. */
    ANDL   = 124, /* Bitwise AND on big operands. */
    ORL    = 125, /* Bitwise OR on big operands. */
    XORL   = 126, /* Bitwise XOR on big operands. */
    SHLL   = 127, /* Shift left on big operands. */
    SHRL   = 128, /* Shift right on big operands. */
    BNEL   = 129, /* Branch on inequality of big operands. */
    BLTL   = 130, /* Branch on ordered less-than for big operands. */
    BLEL   = 131, /* Branch on ordered less-or-equal for big operands. */
    BGTL   = 132, /* Branch on ordered greater-than for big operands. */
    BGEL   = 133, /* Branch on ordered greater-or-equal for big operands. */
    BEQL   = 134, /* Branch on equality of big operands. */
    CVTLF  = 135, /* Convert big to real. */
    CVTFL  = 136, /* Convert real to big. */
    CVTLW  = 137, /* Convert big to int. */
    CVTWL  = 138, /* Convert int to big. */
    CVTLC  = 139, /* Convert big to string. */
    CVTCL  = 140, /* Convert string to big. */
    NEWCL  = 143, /* Allocate a big channel. */
    NEWZ   = 156, /* Allocate a zero-initialized ADT with a GC map. */
    NEWAZ  = 157, /* Create a zero-initialized array with its element descriptor. */
    RAISE  = 158, /* Raise the supplied Dis string. */
} Opcode; /* Existing Dis instruction numbers from isa.h. */

typedef struct
{
    Token name;                      /* Borrowed source spelling. */
    const Type *result;              /* Interned result type. */
    const Type *formals[FORMAL_LIMIT]; /* Interned argument types. */
    unsigned offsets[FORMAL_LIMIT];  /* Offsets in the callee frame. */
    Site names[FORMAL_LIMIT];        /* Argument locations for the body and symbols. */
    unsigned count;                   /* Number of fixed arguments. */
    unsigned extent;                  /* Frame extent through the last argument. */
    uint32_t signature;               /* Folded MD5 of the structural signature. */
    int variadic;                     /* Accepts encoded C-style format arguments. */
} Prototype;

typedef struct
{
    Token name;     /* Borrowed source spelling. */
    Site site;      /* Source location used by diagnostics and symbols. */
    Value value;    /* Typed local slot. */
    unsigned scope; /* Lexical block declaring this variable. */
    int visible;    /* Set while the declaration is in lexical scope. */
} Local;

typedef struct
{
    Prototype prototype;              /* Body's checked callable interface. */
    Site body;                        /* Block node of the implementation. */
    Local locals[LOCAL_LIMIT];        /* Parameters and locals in source order. */
    unsigned local_count;             /* Locals admitted, including retired scopes. */
    unsigned scope;                   /* Root lexical block ID of this function. */
    unsigned extent;                  /* End of allocated frame storage. */
    unsigned descriptor;              /* Runtime frame descriptor ID. */
    unsigned entry;                   /* First instruction PC for this definition. */
    int exported;                     /* Member of the implemented module interface. */
    unsigned char roots[FRAME_LIMIT / CELL / 8]; /* Collector bitmap of managed frame cells. */
} Function;

struct Module
{
    Token name;              /* Borrowed declaration name. */
    Site members;            /* Module declaration containing member nodes. */
    const Type *type;         /* Interned instance type, allocated lazily. */
    int import_index;        /* Index in the module's runtime load table, or -1. */
    int full_interface;      /* All callable members are needed for a module value. */
};

typedef struct
{
    Module *owner;       /* Interface used by the load. */
    Prototype prototype; /* Checked signature and outgoing argument layout. */
    unsigned index;     /* Final import ordinal within this interface. */
    Site site;          /* Function declaration used for linkage diagnostics. */
} Import;

typedef struct
{
    LimboTree *tree;   /* Owned parsed source. */
    char *path;        /* Owned opened path. */
    int collecting;    /* Set while following this file's include edges. */
    int collected;     /* Its declarations have already been visited. */
} Source;

typedef struct
{
    int op;       /* Existing Dis opcode. */
    Value src;    /* Source operand. */
    Value mid;    /* Optional middle operand. */
    Value dst;    /* Destination or direct branch PC. */
    Site site;    /* Limbo source span. */
    unsigned scope; /* SBL lexical block number. */
} Instruction;

typedef struct
{
    const Type *type; /* Interned literal type. */
    uint64_t bits;   /* Fixed numeric payload or unused for strings and nil. */
    char *text;      /* Owned string bytes, otherwise NULL. */
    size_t length;   /* Length of the counted string. */
} Datum;

typedef struct Loop Loop;
struct Loop
{
    Loop *outer;   /* Borrowed enclosing loop on the compiler stack. */
    int breaks;    /* Index of most recent pending break branch, or -1. */
    int continues; /* Index of most recent pending continue branch, or -1. */
    int selection;       /* Set when this control accepts break only. */
    unsigned body_locals; /* Declaration count before entering the loop body. */
};

typedef struct
{
    unsigned size;                            /* Frame extent or array element size. */
    unsigned char roots[FRAME_LIMIT / CELL / 8]; /* Managed cell bitmap. */
} Descriptor;

typedef struct
{
    Value value;         /* Frame slot with a fixed GC layout. */
    unsigned generation; /* Zero when reusable, otherwise allocation order. */
    int named;           /* Held until its lexical block retires. */
} FrameSlot;

typedef struct
{
    Source sources[SOURCE_LIMIT];             /* Source owners, primary source first. */
    unsigned source_count;                    /* Number of occupied sources. */
    Module modules[MODULE_LIMIT];             /* Visible declared interfaces. */
    unsigned module_count;                    /* Number of declared interfaces. */
    unsigned load_count;                      /* Number of load-table entries. */
    Import imports[IMPORT_LIMIT];             /* Resolved members actually used. */
    unsigned import_count;                    /* Number of populated import slots. */
    Type types[TYPE_LIMIT];                   /* Interned compound return/value types. */
    unsigned alias_depth;                     /* Bound expansion of nested type aliases. */
    unsigned type_count;                      /* Number of populated derived types. */
    Function functions[FUNCTION_LIMIT];       /* Owned body and frame records. */
    unsigned function_count;                  /* Number of function definitions. */
    Instruction code[INSTRUCTION_LIMIT];      /* Lowered body, with resolved branch targets. */
    unsigned code_count;                      /* Next Dis instruction PC. */
    Datum data[DATA_LIMIT];                    /* Literal slots, indexed by MP offset / CELL. */
    Descriptor descriptors[TYPE_LIMIT];      /* Interned call/array layouts after function frames. */
    unsigned descriptor_count;                /* Number of interned call/array descriptors. */
    Local globals[LOCAL_LIMIT];                /* Unexported module variables in MP. */
    unsigned global_count;                    /* Number of declared module variables. */
    unsigned data_count;                      /* Number of initialized slots, including nil. */
    Module *implemented;                      /* Interface of the implemented module. */
    Function *current;                        /* Currently lowered function. */
    Loop *loop;                               /* Nearest enclosing unlabeled loop. */
    FrameSlot frame_slots[FRAME_LIMIT / CELL]; /* Reusable storage in the active function. */
    unsigned frame_count;                     /* Slots laid out above the parameters. */
    unsigned frame_generation;                /* Allocation marker for expression lifetimes. */
    unsigned scope;                           /* Active lexical block number. */
    unsigned next_scope;                      /* Monotonically increasing block counter. */
    const char *const *includes;              /* Borrowed command-line include paths. */
    unsigned include_count;                   /* Number of include search paths. */
    Site declaration_site;                    /* Direct statement or for initializer admitting :=. */
    Site error_site;                          /* Source location of first error, if available. */
    char error[256];                          /* First error, or empty on success. */
} Compiler;

/* EN/RU: Syntax and declarations / синтаксис и объявления. */
Site root_site(const LimboTree *tree);
Site child(Site site);
Site next(Site site);
Site find_child(Site site, const char *kind);
int is_site(Site site, const char *kind);
Cursor cursor(Site site);
Cursor between(Site left, Site right);
Token read_token(Cursor *input);
Token first_token(Site site);
int token_is(Token token, const char *spelling);
int token_equal(Token left, Token right);
int token_name(Token token);
char *read_string(Compiler *c, Site site, Token token, size_t *length);
int read_source(Compiler *c, const char *path);
void compiler_error(Compiler *c, Site site, const char *format, ...);
int declare_module(Compiler *c);
Module *find_module(Compiler *c, Token name);
Value variable(Compiler *c, Token name);
Site own_member(Compiler *c, Token name, unsigned *ordinal);
Site declaration(Site top);
void declare_globals(Compiler *c);
Site find_member(Module *module, Token name, unsigned *ordinal);
Function *find_function(Compiler *c, Token name);
Import *import_function(Compiler *c, Module *module, Token name, Site site);
void use_full_interface(Compiler *c, Module *module);
unsigned ordered_imports(Compiler *c, Module *module, Import **ordered);
int finish_imports(Compiler *c);

/* EN/RU: Layout and instruction formation / разметка и формирование инструкций. */
const Type *primitive(TypeKind kind);
const Type *scalar_type(Token token);
const Type *container_type(Compiler *c, TypeKind kind, const Type *element, Site site);
const Type *tuple_type(Compiler *c, const Type *const *fields, unsigned count, Site site);
const Type *module_type(Compiler *c, Module *module, Site site);
const Type *read_type(Compiler *c, Module *owner, Site site);
int adt_fields(Compiler *c, Type *type, Site declaration, Site names);
int layout_pick(Compiler *c, Type *base, Site pick);
int pick_index(const Type *base, Token tag);
Value pick_tag_value(Compiler *c, Site site, Value value);
const Type *record_type(Compiler *c, Module *owner, Token name, Site site);
const Type *reference_type(Compiler *c, const Type *target, Site site);
const Type *named_type(Compiler *c, Module *owner, Site site);
Type *new_type(Compiler *c, Site site, TypeKind kind);
int add_field(Compiler *c, Type *type, const Type *field_type, Token name, Site site);
int read_prototype(Compiler *c, Module *owner, Site site, Token name, int linkage, Prototype *out);
int sign_function(Compiler *c, Site site, Prototype *fn);
unsigned align_to(unsigned offset, unsigned alignment);
void map_type(unsigned char *map, const Type *type, unsigned offset);
unsigned add_descriptor(Compiler *c, Site site, const Descriptor *descriptor);
void name_frame_slot(Compiler *c, Value value);
void retire_frame_slot(Compiler *c, Value value);
void clear_temporaries(Compiler *c, Site site, unsigned from, unsigned through);
void retire_temporaries(Compiler *c, unsigned from);
void release_temporary_range(Compiler *c, Site site, unsigned from, unsigned through);
void release_temporaries(Compiler *c, Site site, unsigned from);
void release_value(Compiler *c, Site site, Value value);
void initialize_value(Compiler *c, Site site, Value value);
unsigned format_frame(Compiler *c, Site site, const Import *import, const Value *values, unsigned count,
    unsigned *offsets);
Value operand(int mode, int offset);
Value indirect(Value base, unsigned offset, const Type *type);
Value field(Value value, unsigned index);
Value record_literal(Compiler *c, Site site, const Type *type, Site args, int tag);
Value record_reference(Compiler *c, Site site, Value value);
Value snapshot(Compiler *c, Site site, Value value);
Value record_field(Compiler *c, Site site, Value value, Token name);
Value temporary(Compiler *c, const Type *type, Site site);
Value literal(Compiler *c, Site site, Token token);
Value integer(Compiler *c, Site site, int64_t number);
Value nil_value(Compiler *c, Site site);
Value constant(Compiler *c, Site site, Module *owner, Token name);
Value evaluate_constant(Compiler *c, Site site);
int constant_order(const Compiler *c, Value left, Value right);
int emit(Compiler *c, Site site, int op, Value src, Value mid, Value dst);
void patch(Compiler *c, int branch, int target);
void patch_chain(Compiler *c, int branch, unsigned target);
int jump(Compiler *c, Site site);
int compare(Compiler *c, Site site, Token op, Value left, Value right);
void move(Compiler *c, Site site, Value value, Value destination);
Value array_index(Compiler *c, Site site, Value array, Value index);
Value call(Compiler *c, Site site, Function *function, Value module, Import *import, Site args, int spawn);

/* EN/RU: Body lowering and output / трансляция тела и вывод. */
Local *find_local(Compiler *c, Token name);
const Type *local_type(Compiler *c, Token name);
Value declare_local(Compiler *c, Token name, Site site, const Type *type);
Value expression(Compiler *c, Site site);
Value tuple_expression(Compiler *c, Site site);
Value binary(Compiler *c, Site site, Token op, Value left, Value right);
Value convert(Compiler *c, Site site, const Type *target, Value value);
Value length_of(Compiler *c, Site site, Value value);
Value middle_value(Compiler *c, Site site, Value value);
Site same_span(Site site, const char *kind);
Place assignment_place(Compiler *c, Site site);
Value place_read(Compiler *c, Site site, Place place);
void place_write(Compiler *c, Site site, Place place, Value value);
Value postfix(Compiler *c, Site site, int spawn);
Value tag_expression(Compiler *c, Site site);
void spawn_statement(Compiler *c, Site site);
Value channel_create(Compiler *c, Site site);
Value channel_recv(Compiler *c, Site site, Value channel);
Value channel_send(Compiler *c, Site site, Value channel, Value value);
Value array_create(Compiler *c, Site site);
unsigned enter_scope(Compiler *c);
void leave_scope(Compiler *c, Site site, unsigned enclosing, int ends);
int lower_block(Compiler *c, Site site);
int lower_pick(Compiler *c, Site site);
int lower_alt(Compiler *c, Site site);
int lower_case(Compiler *c, Site site);
int lower_module(Compiler *c);
int write_module(Compiler *c, FILE *out, const char *path);
int write_symbols(Compiler *c, FILE *out);
#endif
