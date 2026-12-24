/* Copyright (c) 2026 bhgv
 * EN: Own the independently lowered constructor and traits of an AS3 document.
 * RU: Владеть отдельно пониженными конструктором и членами документа AS3.
 */
#ifndef FIR_ABC_CLASS_H
#define FIR_ABC_CLASS_H
#include "fir_abc_project.h"

/* EN: Select the trait side implemented by a member body or interface signature.
 * RU: Указать сторону члена для тела или сигнатуры интерфейса. */
typedef enum
{
    FIR_ABC_ACCESSOR_NONE, /* Ordinary method or field. / Обычный метод или поле. */
    FIR_ABC_ACCESSOR_GET,  /* Property read. / Чтение свойства. */
    FIR_ABC_ACCESSOR_SET   /* Property write. / Запись свойства. */
} FirAbcAccessor;


/* EN: Select the trait visibility used by the source linker and ABC writer.
 * RU: Указать видимость члена для компоновщика и записи ABC. */
typedef enum
{
    FIR_ABC_VISIBLE = 0,       /* Public or explicit namespace. / Открытое или явное пространство. */
    FIR_ABC_PRIVATE = 1,       /* Lexical class only. / Только текущий класс. */
    FIR_ABC_PROTECTED = 2,     /* Instance trait usable by subclasses. / Член экземпляра для подклассов. */
    FIR_ABC_INTERNAL = 3       /* Package member. / Член пакета. */
} FirAbcVisibility;


/* EN: Store trailing authored defaults in parameter order.
 * RU: Хранить авторские значения в порядке последних параметров. */
typedef struct
{
    unsigned count;                   /* Initialized prefix. / Число значений. */
    FirAbcDefault values[FIR_AS_ARGUMENTS]; /* Literals in signature order. / Литералы сигнатуры. */
} FirAbcDefaults;


/* EN: Source declaration and its optional owned method stream.
 * RU: Декларация исходника и принадлежащий ей поток метода. */
typedef struct
{
    char name[FIR_TEXT];      /* Local name with optional URI. / Имя с необязательным URI. */
    FILE *body;               /* Owned complete FIR for a method. NULL for a slot. */
    FILE *initializer;        /* Owned expression FIR for a slot. / Собственный FIR выражения поля. */
    FirAbcType type;             /* Slot type or method result. / Тип поля или результата. */
    unsigned parameters;      /* Number of formals. / Число формальных параметров. */
    FirAbcType parameter_types[FIR_AS_ARGUMENTS]; /* Declared types in parameter order. */
    FirAbcVisibility visibility; /* Declared member visibility. / Видимость члена. */
    int static_member;        /* Class trait rather than instance storage. / Член класса. */
    int constant_member;      /* Read-only slot. / Поле константы. */
    FirAbcDefault initial;    /* Optional slot literal. / Необязательное начальное значение поля. */
    int override_member;      /* Explicit override of a public instance method. */
    unsigned line;            /* Physical declaration line for link diagnostics. */
    int abstract_member;      /* Interface method signature with no executable body. */
    int binary_method;        /* Method body belongs to a linked SWC. / Тело находится в SWC. */
    int final_member;         /* Member disallows an override. / Член final. */
    int binary_variadic;      /* Binary method accepts a rest array. / Метод SWC с rest. */
    int rest_parameter;       /* Authored method binds a rest array. / Исходный метод с rest. */
    int closure_member;       /* ABC body used by newfunction, without a trait. / Тело newfunction без члена класса. */
    int closure_factory;      /* Synthetic method adds only the capture scope. / Фабрика добавляет лишь область захвата. */
    FirAbcAccessor accessor;  /* Getter, setter or an ordinary member. / Вид члена. */
    FirAbcDefaults defaults;  /* Optional trailing parameters. / Последние параметры с умолчаниями. */
    FirAbcMetadataRange metadata; /* Annotations stored in the owning source unit. */
} FirAbcClassMember;


/* EN: Check whether the member has executable implementation in source or linked ABC.
 * RU: Проверить наличие исполняемой реализации в исходнике или связанном ABC. */
static inline int fir_abc_member_callable(const FirAbcClassMember *member)
{
    return member && (member->body || member->binary_method);
}


/* EN: Check a borrowed member for an authored or binary rest parameter.
 * RU: Проверить у заимствованного члена параметр rest из исходника или SWC. */
static inline int fir_abc_member_variadic(const FirAbcClassMember *member)
{
    return member->rest_parameter || member->binary_variadic;
}


/* EN: Snapshot the literal URIs active at an unqualified instance reference.
 * RU: Сохранить литеральные URI, активные при обращении без квалификатора. */
typedef struct
{
    unsigned count; /* Initialized prefix. / Число URI. */
    char uris[FIR_AS_ARGUMENTS - 2][FIR_TEXT]; /* Decoded namespace URIs. / Декодированные URI. */
} FirAbcOpenSet;


/* EN: Copy declarations and own their staged streams until link or disposal.
 * RU: Хранить копии деклараций и их потоки до связывания или очистки. */
typedef struct FirAbcClassSource
{
    FILE *constructor;          /* Owned explicit constructor or NULL. */
    FirAbcClassMember *members; /* Owned members in declaration order. */
    size_t count;               /* Initialized prefix. / Число членов. */
    size_t capacity;            /* Reserved elements. / Число выделенных элементов. */
    FirAbcOpenSet *open_sets;   /* Owned snapshots referenced by staged bodies. / Снимки для тел. */
    unsigned open_count;       /* Initialized snapshots. / Число снимков. */
    unsigned open_capacity;    /* Allocated snapshots. / Ёмкость массива снимков. */
    const char *binary_protected_uri; /* Borrowed binary namespace URI. / URI пространства двоичной базы. */
    const char *qualified_name; /* Borrowed QName from this source unit's metadata. */
    const struct FirAbcClassSource *parent; /* Borrowed, linked authored superclass. */
    unsigned constructor_parameters;       /* Total constructor parameters. */
    int constructor_variadic;      /* Constructor accepts a rest array. / Конструктор с rest. */
    FirAbcType constructor_types[FIR_AS_ARGUMENTS]; /* Declared types of constructor parameters. */
    FirAbcDefaults constructor_defaults;   /* Optional tail of the constructor signature. */
} FirAbcClassSource;


#ifdef __cplusplus
extern "C" {
#endif

/* EN: Lower input through the project parser. Entry receives the script,
 * package function, or implicit constructor. Explicit constructor and methods
 * go to owned streams in declarations. Rejected input leaves no owned streams.
 * Unit retains a parsed export name for dependency diagnostics. Serialize calls.
 * RU: Понизить input общим парсером проекта. В entry записать скрипт, функцию
 * пакета или неявный конструктор. Явный конструктор и методы получают потоки
 * в declarations. При отказе потоки освобождаются и сохраняется имя экспорта.
 * Вызовы выполняются последовательно. */
int fir_source_abc_class(FILE *input, FILE *entry, FirAbcSourceUnit *unit, FirAbcClassSource *declarations,
    char *error, size_t capacity, FirSourceDiagnostic *diagnostic);


/* EN: Lower a project as above, reserving stable homes for named Debug locals.
 * RU: Понизить проект как выше, выделив неизменные регистры именованных переменных Debug. */
int fir_source_abc_class_debug(FILE *input, FILE *entry, FirAbcSourceUnit *unit, FirAbcClassSource *declarations,
    char *error, size_t capacity, FirSourceDiagnostic *diagnostic);


/* EN: Close owned streams and clear source. Accept a zero-initialized table.
 * RU: Закрыть собственные потоки и очистить source. Допускается нулевая таблица. */
void fir_abc_class_dispose(FirAbcClassSource *source);


/* EN: Check the borrowed verified body against copied document declarations
 * and source providers. Report a precise source diagnostic on mismatch.
 * RU: Сверить проверенное тело с декларациями документа и исходниками
 * зависимостей. При несовпадении сообщить позицию ошибки. */
int fir_abc_check_class_links(const FirModule *module, const FirAbcSourceUnit *unit,
    const FirAbcClassSource *declarations, const FirAbcSourceUnit *providers, size_t count,
    FirSourceDiagnostic *diagnostic, char *error, size_t capacity);


/* EN: Emit a linked class, package function or script. For a class, entry
 * contains the constructor and declarations supply its separately parsed traits.
 * Pass null declarations for a package function or script. Borrow provider
 * signatures and report source errors through diagnostic before writing output.
 * RU: Выпустить связанный класс, функцию пакета или скрипт. Для класса entry
 * содержит конструктор, а declarations задаёт разобранные члены. Для функции
 * или скрипта передать нулевой declarations. Сигнатуры заимствуются, сведения
 * об ошибках передаются через diagnostic до записи результата. */
int fir_abc_document(FILE *output, FirModule *entry, const FirAbcSourceUnit *unit,
    const FirAbcClassSource *declarations, const FirAbcSourceUnit *providers, size_t count,
    int optimize, const char *source, FirSourceDiagnostic *diagnostic, char *error, size_t capacity);


/* EN: As fir_abc_document, limiting ABC positions to the inclusive wrapper
 * lines first..last and numbering that span from one. First=0 keeps all lines.
 * RU: Как fir_abc_document, с позициями только в строках обёртки first..last
 * включительно и отсчётом от единицы. First=0 сохраняет все строки. */
int fir_abc_document_span(FILE *output, FirModule *entry, const FirAbcSourceUnit *unit,
    const FirAbcClassSource *declarations, const FirAbcSourceUnit *providers, size_t count,
    int optimize, const char *source, unsigned first, unsigned last,
    FirSourceDiagnostic *diagnostic, char *error, size_t capacity);


/* EN: Borrow one authored source name and its inclusive wrapper coordinates.
 * RU: Заимствовать имя исходника и включительные координаты в обёртке. */
typedef struct
{
    const char *path;           /* Logical DebugFile / имя DebugFile. */
    unsigned first, last;      /* One-based wrapper lines / строки обёртки с единицы. */
} FirAbcSourceRange;


/* EN: As fir_abc_document, with sorted, disjoint source ranges in generated code.
 * Number each range from one and omit debug locations outside it.
 * RU: Как fir_abc_document, с непересекающимися упорядоченными диапазонами.
 * Нумеровать каждый с единицы и опускать позиции за его границами. */
int fir_abc_document_ranges(FILE *output, FirModule *entry, const FirAbcSourceUnit *unit,
    const FirAbcClassSource *declarations, const FirAbcSourceUnit *providers, size_t count,
    const FirAbcSourceRange *ranges, size_t range_count,
    FirSourceDiagnostic *diagnostic, char *error, size_t capacity);

#ifdef __cplusplus
}
#endif
#endif
