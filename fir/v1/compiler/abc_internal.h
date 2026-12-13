/* Copyright (c) 2026 bhgv
 * EN: Private ABC emitter state for one verified scalar FIR module.
 * RU: Закрытое состояние записи ABC для одного проверенного скалярного модуля FIR.
 */
#ifndef FIR_ABC_INTERNAL_H
#define FIR_ABC_INTERNAL_H
#include "fir_abc_project.h"

#define FIR_ABC_LIMIT (2U * 1024U * 1024U) /* Bound each output buffer. / Лимит буфера. */
#define FIR_ABC_TRACE_INDEX 1U            /* QName of the built-in trace. / QName функции trace. */
#define FIR_ABC_DISPLAY_DEPTH 7U          /* Built-in ancestry through MovieClip. / Предки MovieClip. */


/* EN: Owned growable octet buffer with sticky allocation failure.
 * RU: Собственный буфер октетов с сохранением ошибки выделения. */
typedef struct
{
    unsigned char *data; /* Owned allocation. / Собственные данные. */
    size_t size;         /* Bytes written. / Записанные байты. */
    size_t capacity;     /* Allocated byte count. / Размер памяти. */
    int failed;          /* Allocation or range failure. / Ошибка памяти или длины. */
} FirAbcBuffer;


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
    FirAbcBuffer ints;     /* Encoded signed pool values. / Знаковые целые. */
    FirAbcBuffer doubles;  /* Encoded little-endian binary64 values. / Числа binary64. */
    FirAbcBuffer spaces;   /* Encoded package namespaces. / Пространства пакетов. */
    FirAbcBuffer names;    /* Encoded QNames. / Полные имена. */
    FirAbcBuffer strings;  /* Counted pool spellings. / Строки с длинами. */
    unsigned int_count;   /* Entries accepted after index zero. / Число целых. */
    unsigned double_count;/* Entries accepted after index zero. / Число binary64. */
    unsigned string_count;/* Entries accepted after index zero. / Число строк. */
    unsigned space_count; /* Number of package namespaces. / Число пространств. */
    unsigned name_count;  /* Number of QNames. / Число имён. */
    unsigned exported;    /* Exported QName or zero for a script. / Имя экспорта. */
    unsigned class_scopes[FIR_ABC_DISPLAY_DEPTH]; /* Ancestor QNames in scope order. / Имена предков. */
    unsigned class_scope_count;  /* Ancestor prefix for a document. / Число предков документа. */
    FirAbcDisplayBase base;       /* Native superclass of this document. / Нативная база документа. */
    int final_class;             /* Final instance flag. / Флаг final. */
    unsigned label;       /* String used for the function name. / Строка имени. */
    unsigned number;      /* QName for Number. / Полное имя Number. */
    unsigned parameters;  /* Formal registers preceding SSA. / Регистры параметров. */
    unsigned stack;       /* Maximum operand stack used by this body. / Ёмкость стека. */
    unsigned source_file; /* Optional debugfile pool entry. / Запись имени исходника. */
    size_t offsets[FIR_BLOCKS];    /* Instruction starts indexed by verified block. / Начала блоков. */
    FirAbcBranch branches[2 * FIR_LIMIT]; /* At most two edges per instruction. / До двух рёбер на инструкцию. */
    size_t branch_count;          /* Populated relocation count. / Число ссылок. */
} FirAbcProgram;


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


/* EN: Append a checked dotted package/name spelling as one ABC QName.
 * RU: Записать проверенное имя пакета и определения как один ABC QName. */
unsigned fir_abc_qname(FirAbcProgram *program, const char *qualified);


/* EN: Append a body using the supplied method index, stack/local limits, outer
 * and maximum scope depths, and borrowed encoded bytes without exception tables.
 * RU: Записать тело по индексу метода, лимитам стека, регистров и видимости,
 * заимствуя байты инструкций без таблицы исключений. */
void fir_abc_body(FirAbcBuffer *file, unsigned method, unsigned stack, unsigned locals,
    unsigned outer, unsigned scope, const unsigned char *code, size_t size);


/* EN: Prepare ancestor QNames for the checked native display base.
 * RU: Подготовить полные имена предков проверенной нативной базы сцены. */
void fir_abc_class_names(FirAbcProgram *program);


/* EN: Append class/instance/script records and bodies for the lowered constructor.
 * RU: Дописать записи класса, экземпляра и скрипта с телами конструктора. */
void fir_abc_class(FirAbcBuffer *file, const FirAbcProgram *program, const FirModule *module);


/* EN: Lower and patch one verified FIR instruction sequence. Report an unsupported
 * operation or a resource failure in error/capacity and return zero.
 * RU: Преобразовать проверенный FIR и разрешить переходы. При неподдержанном
 * действии или исчерпании ресурсов вернуть ноль и записать error/capacity. */
int fir_abc_lower(FirAbcProgram *program, const FirModule *module, char *error, size_t capacity);
#endif
