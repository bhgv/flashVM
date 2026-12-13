/* Copyright (c) 2026 bhgv
 * EN: Describe package declarations from one native AS3 source translation.
 * RU: Декларации пакетов одного нативно скомпилированного исходника AS3.
 */
#ifndef FIR_ABC_PROJECT_H
#define FIR_ABC_PROJECT_H
#include "fir_abc.h"
#include <string.h>

#define FIR_ABC_IMPORT_LIMIT 32U /* Maximum explicit imports in a source unit. */
#define FIR_ABC_INTERFACE_LIMIT 8U /* Maximum direct interface edges in a source unit. */


/* EN: Native inheritance admitted by the document-class source profile.
 * RU: Нативное наследование в профиле исходников класса документа. */
typedef enum
{
    FIR_ABC_NO_BASE,    /* Script or package function. / Скрипт или функция. */
    FIR_ABC_SPRITE,     /* flash.display.Sprite */
    FIR_ABC_MOVIECLIP,  /* flash.display.MovieClip */
    FIR_ABC_OBJECT,     /* Core Object with ordinary instance traits. */
    FIR_ABC_INTERFACE, /* Abstract instance signatures without a superclass. */
    FIR_ABC_AUTHORED_BASE, /* Superclass awaits project binding. / База из исходников. */
    FIR_ABC_SIMPLEBUTTON  /* flash.display.SimpleButton, with an authored symbol. */
} FirAbcDisplayBase;


/* EN: One imported name and its original UTF-8 token range.
 * RU: Импортированное имя и диапазон его первого токена UTF-8. */
typedef struct
{
    char name[FIR_TEXT]; /* Full package spelling with dots. */
    long offset;        /* First token's zero-based byte position. */
    size_t length;      /* Byte width of the first token. */
    int line;           /* Physical source line, starting at one. */
} FirAbcImport;


/* EN: Bounded caller-owned declaration metadata accompanying the emitted FIR.
 * RU: Ограниченные метаданные деклараций, принадлежащие владельцу FIR. */
typedef struct
{
    char exported[FIR_TEXT];                 /* Exported class/function QName, or empty for a script. */
    unsigned parameters;                     /* Ordered Number formals of the exported function. */
    FirAbcDisplayBase base;                   /* Native base for a document. / База документа. */
    int final_class;                          /* Disallow derived authored classes. / Запрет наследования. */
    FirAbcImport imports[FIR_ABC_IMPORT_LIMIT];/* Imports in authored order. */
    unsigned count;                          /* Initialized prefix of imports. */
    unsigned optional_parameters;             /* Trailing defaults of a Number function. */
    int variadic;                             /* External function accepts additional arguments. */
    FirAbcImport superclass;                  /* Authored superclass QName and source location. */
    FirAbcImport interfaces[FIR_ABC_INTERFACE_LIMIT]; /* Direct implements or interface extends edges. */
    unsigned interface_count;                 /* Initialized direct interface references. */
    double parameter_defaults[FIR_AS_ARGUMENTS]; /* Trailing Number literals for an authored function. */
} FirAbcSourceUnit;


/* EN: Identify a borrowed qualified name resolved from the player, or return no base.
 * RU: Определить нативную базу по заимствованному полному имени. */
static inline FirAbcDisplayBase fir_abc_display_base(const char *name)
{
    if (!strcmp(name, "Object"))
    {
        return FIR_ABC_OBJECT;
    }
    if (!strcmp(name, "flash.display.Sprite"))
    {
        return FIR_ABC_SPRITE;
    }
    if (!strcmp(name, "flash.display.MovieClip"))
    {
        return FIR_ABC_MOVIECLIP;
    }
    if (!strcmp(name, "flash.display.SimpleButton"))
    {
        return FIR_ABC_SIMPLEBUTTON;
    }
    return FIR_ABC_NO_BASE;
}


#ifdef __cplusplus
extern "C" {
#endif

/* EN: Compile one AS3 source stream to marked project FIR and copy its
 * declarations to unit. Borrow streams and diagnostics. Serialized like
 * fir_source_ex. Failure writes no FIR and keeps only a parsed export name
 * for locating a bad library snapshot.
 * RU: Скомпилировать один поток AS3 в размеченный FIR и скопировать декларации
 * в unit. Потоки и диагностика заимствованы. Вызовы последовательны, как
 * fir_source_ex. При ошибке FIR не выдаётся. Разобранное имя экспорта
 * сохраняется для указания на ошибочный буфер библиотеки. */
int fir_source_abc_module(FILE *input, FILE *output, FirAbcSourceUnit *unit,
    char *error, size_t capacity, FirSourceDiagnostic *diagnostic);


/* EN: Check imports and calls from verified module against the isolated project
 * declarations. unit and providers borrow metadata for sources and linked ABC.
 * Failure reports a source token span or statement line in diagnostic.
 * RU: Сверить импорты и вызовы проверенного module с декларациями проекта.
 * Метаданные исходников и связанного ABC заимствуются. При ошибке diagnostic содержит
 * диапазон токена либо строку оператора. */
int fir_abc_check_links(const FirModule *module, const FirAbcSourceUnit *unit,
    const FirAbcSourceUnit *providers, size_t count, FirSourceDiagnostic *diagnostic,
    char *error, size_t capacity);


/* EN: Verify and emit the selected source unit to caller-owned output as ABC
 * 46.16. Use source for debugfile. Retain neither metadata nor streams.
 * Source and backend failures write nothing. An I/O error may leave a prefix.
 * RU: Проверить единицу исходника и записать ABC 46.16 в output владельца.
 * Использовать source для debugfile. Метаданные и потоки не удерживаются.
 * Ошибки компиляции сохраняют вывод, а ошибки записи могут оставить префикс. */
int fir_abc_module(FILE *output, FirModule *module, const FirAbcSourceUnit *unit,
    const char *source, char *error, size_t capacity);

#ifdef __cplusplus
}
#endif
#endif
