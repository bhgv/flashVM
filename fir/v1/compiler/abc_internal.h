/* Copyright (c) 2026 bhgv
 * EN: Private ABC emitter state for one verified scalar FIR module.
 * RU: Закрытое состояние записи ABC для одного проверенного скалярного модуля FIR.
 */
#ifndef FIR_ABC_INTERNAL_H
#define FIR_ABC_INTERNAL_H
#include "fir_abc_class.h"

#define FIR_ABC_LIMIT (2U * 1024U * 1024U) /* Bound each output buffer. / Лимит буфера. */
#define FIR_ABC_TRACE_INDEX 1U            /* QName of the built-in trace. / QName функции trace. */
#define FIR_ABC_DISPLAY_DEPTH 7U          /* Built-in ancestry through MovieClip. / Предки MovieClip. */
#define FIR_ABC_CLASS_SCOPES 32U          /* Runtime class scope budget. / Бюджет областей класса. */
#define ABC_SCRIPT_INITIALIZER 0U  /* Script method index. / Индекс метода скрипта. */
#define ABC_CLASS_INITIALIZER 1U   /* Static initialization. / Статический инициализатор. */
#define ABC_INSTANCE_INITIALIZER 2U /* Document constructor. / Конструктор документа. */
#define ABC_DOCUMENT_INITIALIZERS 3U /* Script, class and instance initializers. / Три инициализатора. */
#define ABC_METHOD_NEED_REST 0x04U /* Pass trailing arguments in an Array. / Передать остальные аргументы в Array. */
#define ABC_METHOD_NEED_ACTIVATION 0x02U /* Own declared lexical slots. / Владеть объявленными лексическими слотами. */
#define ABC_WILDCARD_LOCAL_REF UINT_MAX /* Cell without a typed activation slot. / Ячейка без типизированного слота. */
#define ABC_METHOD_SETS_DXNS 0x40U /* Method can change its XML default. / Метод задаёт пространство XML. */


/* EN: Owned growable octet buffer with sticky allocation failure.
 * RU: Собственный буфер октетов с сохранением ошибки выделения. */
typedef struct
{
    unsigned char *data; /* Owned allocation. / Собственные данные. */
    size_t size;         /* Bytes written. / Записанные байты. */
    size_t capacity;     /* Allocated byte count. / Размер памяти. */
    int failed;          /* Allocation or range failure. / Ошибка памяти или длины. */
} FirAbcBuffer;


/* EN: One ABC exception entry with body-relative code positions.
 * RU: Запись исключения ABC с позициями относительно начала кода тела. */
typedef struct
{
    unsigned from;   /* First protected byte. / Первый защищённый байт. */
    unsigned to;     /* Exclusive end of protection. / Исключающий конец. */
    unsigned target; /* Entry receiving the thrown value. / Вход обработчика. */
    unsigned type;   /* QName pool index or wildcard zero. / Индекс QName или ноль. */
} FirAbcException;


/* EN: Own exception entries and encoded lexical traits for a method body.
 * RU: Владеть записями исключений и закодированными лексическими слотами тела метода. */
typedef struct
{
    FirAbcException *items; /* Owned entries. / Собственные записи. */
    unsigned count;         /* Initialized count. / Число записей. */
    unsigned prefix;        /* Bytes later prepended to the body. / Длина префикса тела. */
    FirAbcBuffer traits;    /* Encoded activation traits. / Закодированные слоты активации. */
    unsigned trait_count;   /* Number of activation traits. / Число слотов активации. */
} FirAbcBodyTables;


/* EN: Own lowered bytecode and the verified local/stack bounds for one ABC body.
 * RU: Владеть байткодом и проверенными пределами регистра и стека тела ABC. */
typedef struct
{
    FirAbcBuffer code; /* Owned instructions. / Собственные инструкции. */
    FirAbcBodyTables tables; /* Owned handler table. / Таблица обработчиков. */
    unsigned stack;   /* Maximum operand stack. / Предел стека. */
    unsigned locals;  /* Receiver, formals and FIR value registers. / Регистры тела. */
    unsigned flags;   /* Method flags derived from the body. / Флаги, вычисленные по телу. */
} FirAbcBody;


/* EN: Pool indices for the trailing defaults of a method signature.
 * RU: Индексы пула для последних параметров сигнатуры с умолчаниями. */
typedef struct
{
    unsigned count;                    /* Initialized prefix. / Число записей. */
    unsigned values[FIR_AS_ARGUMENTS]; /* Constant pool indices in source order. */
    unsigned kinds[FIR_AS_ARGUMENTS];  /* ABC literal tags in the same order. */
} FirAbcEncodedDefaults;


/* EN: Own compiled member indices, defaults and body.
 * RU: Владеть индексами, умолчаниями и телом члена. */
typedef struct
{
    FirAbcBody body;        /* Owned method code, empty for slots. / Код метода. */
    unsigned name;         /* Member QName pool index. / Индекс имени члена. */
    unsigned label;        /* Method name string. / Строка имени метода. */
    unsigned index;        /* Method table index or slot id. / Индекс метода или слота. */
    unsigned type;         /* Slot or result type QName. / QName типа поля или результата. */
    unsigned default_kind; /* ABC slot literal kind. / Вид литерала поля. */
    unsigned default_value;/* ABC slot literal index. / Индекс литерала поля. */
    unsigned parameters[FIR_AS_ARGUMENTS]; /* Encoded QName for each method parameter. */
    FirAbcEncodedDefaults defaults; /* Staged method defaults. / Умолчания метода. */
} FirAbcEncodedMember;


/* EN: Borrow the declaration and link-time context for secondary method bodies.
 * RU: Заимствовать декларации и контекст связывания отдельных тел методов. */
typedef struct
{
    const FirAbcClassSource *source;    /* Parsed class streams. / Потоки класса. */
    const FirAbcSourceUnit *providers; /* Package definitions. / Определения пакетов. */
    size_t count;                      /* Number of definitions. / Число определений. */
    int optimize;                      /* Apply checked FIR optimization. / Оптимизация FIR. */
    FirSourceDiagnostic *diagnostic;   /* Caller-owned first source error. / Первая ошибка. */
    unsigned first_source_line;        /* First authored line in a wrapper, zero for all. / Начало исходника. */
    unsigned last_source_line;         /* Last authored line in a wrapper. / Конец исходника. */
    const FirAbcSourceRange *ranges;    /* Per-method source ranges / диапазоны исходников методов. */
    size_t range_count;                /* Number of borrowed ranges / число заимствованных диапазонов. */
} FirAbcDocumentLink;


/* EN: Deferred signed displacement to a verified block.
 * RU: Отложенное знаковое смещение к проверенному блоку. */
typedef struct
{
    size_t at; /* Byte position of the s24 immediate. / Позиция s24. */
    int block; /* Verified FIR block index. / Индекс блока FIR. */
} FirAbcBranch;


/* EN: Own the ABC code, staged pools and relocations for the current script.
 * RU: Владеть кодом ABC, пулами и ссылками текущего скрипта. */
typedef struct
{
    FirAbcBuffer code;     /* Instructions and immediate operands. / Инструкции и операнды. */
    FirAbcBodyTables tables; /* Owned handlers for the active body. / Обработчики текущего тела. */
    FirAbcBuffer ints;     /* Encoded signed pool values. / Знаковые целые. */
    FirAbcBuffer uints;    /* Encoded unsigned pool values. / Беззнаковые целые. */
    FirAbcBuffer doubles;  /* Encoded little-endian binary64 values. / Числа binary64. */
    FirAbcBuffer spaces;   /* Encoded package namespaces. / Пространства пакетов. */
    FirAbcBuffer space_sets; /* Encoded sets of visible namespaces. / Наборы видимых пространств. */
    FirAbcBuffer names;    /* Encoded QNames. / Полные имена. */
    FirAbcBuffer strings;  /* Counted pool spellings. / Строки с длинами. */
    unsigned int_count;   /* Entries accepted after index zero. / Число знаковых целых. */
    unsigned uint_count;  /* Entries accepted after index zero. / Число беззнаковых целых. */
    unsigned double_count;/* Entries accepted after index zero. / Число binary64. */
    unsigned string_count;/* Entries accepted after index zero. / Число строк. */
    unsigned space_count; /* Number of package namespaces. / Число пространств. */
    unsigned protected_space; /* Instance's own protected namespace, or zero. */
    unsigned space_set_count; /* Number of namespace sets. / Число наборов пространств. */
    unsigned name_count;  /* Number of QNames. / Число имён. */
    unsigned public_late; /* Shared public MultinameL pool entry. / Общее динамическое имя. */
    unsigned exported;    /* Exported QName or zero for a script. / Имя экспорта. */
    const FirAbcMetadata *metadata; /* Borrowed source annotations. / Аннотации исходника. */
    unsigned metadata_names[FIR_ABC_METADATA_ENTRIES]; /* Encoded annotation names. */
    unsigned metadata_keys[FIR_ABC_METADATA_VALUES];   /* Encoded argument keys. */
    unsigned metadata_values[FIR_ABC_METADATA_VALUES]; /* Encoded argument values. */
    unsigned class_scopes[FIR_ABC_CLASS_SCOPES]; /* Ancestor QNames in scope order. / Имена предков. */
    unsigned class_scope_count;  /* Ancestor prefix for a document. / Число предков документа. */
    unsigned interfaces[FIR_ABC_INTERFACE_LIMIT]; /* Qualified names of direct interface parents. */
    unsigned interface_count;   /* Initialized prefix of interface names. */
    unsigned constructor_parameters; /* Formal count of the instance initializer. */
    unsigned root_parameters[FIR_AS_ARGUMENTS]; /* Encoded formals of constructor or function. */
    unsigned root_result;        /* Encoded package result. / Тип результата функции пакета. */
    unsigned package_task;       /* Task QName for an async package export. / QName результата задачи. */
    unsigned package_rest;       /* Array QName for a packed worker tail. / QName массива для rest. */
    FirAbcEncodedDefaults root_defaults; /* Constructor or package function defaults. */
    int explicit_super;          /* Constructor FIR supplies the base dispatch. */
    FirAbcDisplayBase base;       /* Native superclass of this document. / Нативная база документа. */
    int final_class;             /* Final instance flag. / Флаг final. */
    int dynamic_class;           /* Omit the sealed bit for dynamic classes. / Без флага sealed. */
    int constructor;             /* Emit the base call for the active body. / Вызвать базу. */
    int value_result;            /* Active method returns a value. / Метод возвращает значение. */
    int closure_body;            /* Active nested launcher has a retained capture scope. / Запуск хранит область захвата. */
    int closure_factory;         /* Active factory adds the capture scope. / Фабрика добавляет область захвата. */
    unsigned initializing_slot; /* QName receiving the current initializer. / Имя поля для записи. */
    FirAbcBody root;             /* Staged constructor code. / Код конструктора. */
    FirAbcBody class_init;       /* Class initialization in source order. / Инициализация класса. */
    const FirAbcClassSource *document; /* Borrowed member declarations. / Декларации членов. */
    const FirAbcDocumentLink *link; /* Borrowed providers during lowering. / Поставщики при понижении. */
    const char *scope_name;    /* Borrowed qualified class or function name. / Полное имя класса или функции. */
    FirAbcEncodedMember *members; /* Owned member indices and code. / Индексы и код членов. */
    unsigned method_count;       /* Additional authored methods. / Число авторских методов. */
    unsigned void_type;          /* QName for void. / Полное имя void. */
    unsigned label;       /* String used for the function name. / Строка имени. */
    unsigned number;      /* QName for Number. / Полное имя Number. */
    unsigned parameters;  /* Fixed formal registers preceding SSA. / Регистры обычных параметров. */
    unsigned rest_parameter; /* One extra incoming Array register if variadic. / Регистр массива rest. */
    const FirAbcType *parameter_types; /* Borrowed declared types of the active body. */
    unsigned stack;       /* Maximum operand stack used by this body. / Ёмкость стека. */
    unsigned body_flags;  /* Method flags for the body being emitted. / Флаги текущего тела. */
    unsigned source_file; /* Optional debugfile pool entry. / Запись имени исходника. */
    unsigned shared_local[FIR_LIMIT]; /* Ref slot ID or wildcard sentinel. / Номер слота Ref или признак *. */
    unsigned capture_register; /* Register holding the shared activation. / Регистр общей активации. */
    size_t offsets[FIR_BLOCKS];    /* Instruction starts indexed by verified block. / Начала блоков. */
    FirAbcBranch branches[2 * FIR_LIMIT]; /* At most two edges per instruction. / До двух рёбер на инструкцию. */
    size_t branch_count;          /* Populated relocation count. / Число ссылок. */
} FirAbcProgram;


/* EN: Set the register layout for the next body, borrowing types of the fixed parameters.
 * RU: Задать регистры очередного тела, заимствуя типы обычных параметров. */
static inline void fir_abc_parameters(FirAbcProgram *program, unsigned count, const FirAbcType *types, int rest)
{
    program->parameters = count;
    program->parameter_types = types;
    program->rest_parameter = rest != 0;
}


/* EN: Count the receiver and incoming arguments before the compiler's SSA locals.
 * RU: Сосчитать регистры получателя и аргументов перед локальными SSA. */
static inline unsigned fir_abc_local_start(const FirAbcProgram *program)
{
    return 1U + program->parameters + program->rest_parameter;
}


/* EN: Get the FIR operand type of a one-based incoming register, or void if absent.
 * RU: Получить тип FIR входного регистра от единицы, либо void для отсутствующего. */
static inline FirType fir_abc_incoming_type(const FirAbcProgram *program, unsigned slot)
{
    if (slot && slot <= program->parameters)
    {
        return fir_abc_parameter_value(program->parameter_types[slot - 1U].kind);
    }
    return program->rest_parameter && slot == program->parameters + 1U ? T_ANY : T_VOID;
}


/* EN: Append size borrowed bytes, recording limit and allocation failures.
 * RU: Дописать size заимствованных байтов, сохраняя ошибки длины и выделения. */
void fir_abc_bytes(FirAbcBuffer *buffer, const void *data, size_t size);


/* EN: Append the low octet of value. / RU: Дописать младший октет value. */
void fir_abc_byte(FirAbcBuffer *buffer, unsigned value);


/* EN: Encode a variable-width U32 used by the ABC pools and headers.
 * RU: Записать U32 переменной длины для пулов и заголовков ABC. */
void fir_abc_uint(FirAbcBuffer *buffer, uint32_t value);


/* EN: Append an opcode and its U30 operand to the borrowed buffer.
 * RU: Дописать код операции с операндом U30 в заимствованный буфер. */
void fir_abc_operand(FirAbcBuffer *buffer, unsigned opcode, unsigned value);


/* EN: Append a counted UTF-8 pool string.
 * RU: Дописать строку UTF-8 с длиной в пул. */
unsigned fir_abc_string(FirAbcProgram *program, const char *value);

#define ABC_TRAIT_METADATA 0x40U /* Trait has a trailing metadata index list. */


/* EN: Write the metadata table using the validated and indexed program entries.
 * RU: Записать таблицу метаданных с проверенными индексами программы. */
void fir_abc_write_metadata(FirAbcBuffer *file, const FirAbcProgram *program);


/* EN: Append the nonempty metadata index list of a trait to file.
 * RU: Дописать в file непустой список индексов метаданных члена. */
void fir_abc_write_trait_metadata(FirAbcBuffer *file, FirAbcMetadataRange range);


/* EN: Append a checked dotted package/name spelling as one ABC QName.
 * RU: Записать проверенное имя пакета и определения как один ABC QName. */
unsigned fir_abc_qname(FirAbcProgram *program, const char *qualified);


/* EN: Append a QName in a pre-existing namespace using borrowed local name.
 * RU: Записать QName в существующем пространстве с заимствованным коротким именем. */
unsigned fir_abc_name_in(FirAbcProgram *program, const char *name, unsigned space);


/* EN: Encode a public or explicitly namespaced member operand as an exact QName.
 * RU: Закодировать открытый или квалифицированный операнд члена в точное полное имя. */
unsigned fir_abc_authored_name(FirAbcProgram *program, const char *operand);


/* EN: Resolve the visible trait for a verified class-qualified FIR instruction.
 * Borrow the qualified caller name and providers for this call. Return NULL for external
 * classes without traits and set error only on invalid or inaccessible names.
 * RU: Разрешить видимый член проверенной инструкции с именем класса.
 * Заимствовать полное имя вызывающего и декларации. Для внешнего класса без сведений
 * вернуть NULL. При неверном или недоступном имени записать error. */
const FirAbcClassMember *fir_abc_static_trait(const FirModule *module, const FirInstruction *ins,
    const char *scope_name, const FirAbcSourceUnit *providers, size_t count, const char **error);


/* EN: Reserve the name whose local part is supplied at runtime in the public namespace.
 * RU: Сохранить публичное имя, локальная часть которого вычисляется при исполнении. */
unsigned fir_abc_public_late(FirAbcProgram *program);


/* EN: Emit an E4X runtime name using either a runtime namespace or the borrowed URI set.
 * RU: Записать вычисляемое имя E4X с динамическим пространством или набором URI. */
unsigned fir_abc_xml_late(FirAbcProgram *program, const char *const *uris, unsigned count,
                          unsigned flags);


/* EN: Add a copied binary64 constant and return its pool index.
 * RU: Добавить константу binary64 и вернуть индекс в пуле. */
unsigned fir_abc_double(FirAbcProgram *program, double value);


/* EN: Validate types and encode the trailing optional literals before pool emission.
 * RU: Сверить типы и закодировать последние необязательные аргументы до записи пула. */
int fir_abc_defaults(FirAbcProgram *program, FirAbcEncodedDefaults *options,
    const FirAbcType *types, unsigned total, unsigned count, const FirAbcDefault *values);


/* EN: Fill the caller's QName indices for the declared formal types before pool emission.
 * RU: Записать индексы полных имён объявленных типов параметров до записи пула. */
int fir_abc_formals(FirAbcProgram *program, unsigned *names, const FirAbcType *types, unsigned total);


/* EN: Append method flags and the optional parameter table if present.
 * RU: Записать флаги метода и таблицу умолчаний при её наличии. */
void fir_abc_method_options(FirAbcBuffer *file, const FirAbcEncodedDefaults *options, unsigned body_flags);


/* EN: Declare one class-unique namespace using a borrowed display name.
 * RU: Создать уникальное пространство класса с заимствованным именем. */
unsigned fir_abc_private_space(FirAbcProgram *program, const char *name);


/* EN: Encode the internal namespace of the package owning qualified.
 * RU: Записать внутреннее пространство пакета имени qualified. */
unsigned fir_abc_internal_space(FirAbcProgram *program, const char *qualified);


/* EN: Encode a protected namespace from an exact SWC URI or a source class name.
 * RU: Записать защищённое пространство из URI SWC либо имени класса исходника. */
unsigned fir_abc_protected_space(FirAbcProgram *program, const char *name, int exact);

/* EN: Intern the method namespace for an exported interface.
 * RU: Сохранить пространство имён методов экспортируемого интерфейса. */
unsigned fir_abc_interface_space(FirAbcProgram *program, const char *name);


/* EN: Return the authored read or write QName index, zero for an unavailable side.
 * RU: Вернуть индекс QName стороны чтения или записи, ноль при её отсутствии. */
unsigned fir_abc_member_index(FirAbcProgram *program, const char *name, int write);


/* EN: Append a body using the supplied method index, stack/local limits, outer
 * and maximum scope depths, and borrowed bytes and optional exception table.
 * RU: Записать тело по индексу метода, лимитам стека, регистров и видимости,
 * заимствуя байты инструкций и необязательную таблицу исключений. */
void fir_abc_body(FirAbcBuffer *file, unsigned method, unsigned stack, unsigned locals,
    unsigned outer, unsigned scope, const unsigned char *code, size_t size, const FirAbcBodyTables *exceptions);


/* EN: Prepare ancestor QNames for the checked native display base.
 * RU: Подготовить полные имена предков проверенной нативной базы сцены. */
int fir_abc_class_names(FirAbcProgram *program, const FirAbcClassSource *source);


/* EN: Append class/instance/script records and bodies for the lowered constructor.
 * RU: Дописать записи класса, экземпляра и скрипта с телами конструктора. */
void fir_abc_class(FirAbcBuffer *file, const FirAbcProgram *program);


/* EN: Collect member constants, then validate/lower bodies using borrowed workspace.
 * The workspace's constructor FIR is consumed first and can be overwritten afterwards.
 * RU: Собрать константы и проверить тела через заимствованный модуль.
 * Конструктор обрабатывается первым, затем модуль можно переписать. */
int fir_abc_class_bodies(FirAbcProgram *program, FirModule *workspace, const FirAbcSourceUnit *unit,
    const FirAbcDocumentLink *link, char *error, size_t capacity);


/* EN: Lower and patch one verified FIR instruction sequence. Report an unsupported
 * operation or a resource failure in error/capacity and return zero.
 * RU: Преобразовать проверенный FIR и разрешить переходы. При неподдержанном
 * действии или исчерпании ресурсов вернуть ноль и записать error/capacity. */
int fir_abc_lower(FirAbcProgram *program, const FirModule *module, char *error, size_t capacity);
#endif
