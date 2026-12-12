/* Standalone C99 syntax API; no argv, output streams, exit or subprocesses. */
#ifndef as3_FRONTEND_H
#define as3_FRONTEND_H
/* UTF-8 scanner units and the 2 MiB input bound require octets and >=32-bit int. */
#include <limits.h>

#if CHAR_BIT != 8 || INT_MAX < 2147483647
#error "This syntax frontend requires 8-bit bytes and at least 32-bit int"
#endif
#include <stddef.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C"
{
#endif
/* Caller-owned first-error result; copied fields contain no borrowed source pointers. */
typedef struct
{
    int code;          /* Parser error code; negative values identify host/limit failures. */
    int line;          /* Source line reported by the scanner for the first diagnostic. */
    int column;        /* Source column reported by the scanner for the first diagnostic. */
    long offset;       /* Source byte offset reported by the scanner. */
    char message[256]; /* Inline, terminated diagnostic text; no separate allocation. */
} As3Diagnostic;


/* Return 1 accepted / 0 rejected. Optional caller-owned diagnostic.
     * Input bytes/stream remain caller-owned. Sequential calls reset parser state;
     * serialize calls to this parser externally (not reentrant). */
int as3_check(const void *bytes, size_t size, As3Diagnostic *diagnostic);


int as3_read(FILE *input, As3Diagnostic *diagnostic);


/* EN: Declaration kinds recorded by Coco/R while reading one AS3 file.
 * RU: Виды деклараций, записываемых Coco/R при чтении файла AS3. */
typedef enum
{
    AS3_DECL_PACKAGE,   /* Named or anonymous package. */
    AS3_DECL_IMPORT,    /* Import of a class or wildcard. */
    AS3_DECL_CLASS,     /* Class with its body as lexical parent. */
    AS3_DECL_INTERFACE, /* Interface including its signatures. */
    AS3_DECL_FUNCTION,  /* Named function, method or accessor. */
    AS3_DECL_ASINC,     /* Named function with the asinc modifier. */
    AS3_DECL_VARIABLE,  /* One var/const binding. */
    AS3_DECL_NAMESPACE  /* Source namespace declaration. */
} As3DeclarationKind;

#define AS3_DECL_NO_PARENT ((size_t)-1) /* This declaration belongs to the translation unit. */


/* EN: Source ranges and parent index. All offsets are bytes into the original input.
 * RU: Диапазоны исходника и индекс родителя. Смещения заданы в байтах исходника. */
typedef struct
{
    As3DeclarationKind kind; /* Grammatical kind. */
    size_t parent;           /* Index in the same list, or AS3_DECL_NO_PARENT. */
    size_t begin;            /* Inclusive beginning at the declaration keyword or name. */
    size_t end;              /* Exclusive end after the last consumed token. */
    size_t name;             /* Inclusive name start, zero for anonymous package. */
    size_t name_size;        /* Counted spelling, zero for an anonymous package. */
} As3Declaration;


/* EN: Owned declaration tree in source order. Parent indices precede their children.
 * RU: Дерево деклараций в порядке исходника. Индексы родителей предшествуют детям. */
typedef struct
{
    As3Declaration *items; /* Owned allocation, released with as3_declarations_free. */
    size_t count;          /* Number of published declarations. */
} As3Declarations;


/* EN: Parse data and publish declarations into an empty out. On failure out is empty.
 * Borrow data only during the call. Serialize with as3_check and as3_read.
 * RU: Разобрать data и записать декларации в пустой out. При ошибке out пуст.
 * data заимствуется на время вызова. Вызовы с as3_check и as3_read последовательны. */
int as3_collect_declarations(const void *data, size_t size, As3Declarations *out, As3Diagnostic *diagnostic);


/* EN: Release the declarations and clear their owner, which may be null.
 * RU: Освободить декларации и очистить владельца, допускается null. */
void as3_declarations_free(As3Declarations *declarations);
#ifdef __cplusplus
}
#endif
#endif
