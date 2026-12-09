/* Copyright (c) 2026 bhgv
 * EN: Native Limbo source-script loading and copied shell diagnostics.
 * RU: Нативная загрузка скриптов Limbo и копии диагностики оболочки.
 */
#ifndef DVM_SCRIPT_H
#define DVM_SCRIPT_H
#include "compiler_limbo.h"

struct Module;
struct SblMap;

enum
{
    DVM_SCRIPT_DIAGNOSTIC, /* Open an error location and display its note. */
    DVM_SCRIPT_EDIT,       /* Open an ordinary file from the shell. */
    DVM_SCRIPT_TRANSFER    /* No event, the diagnostic wait yielded to migration. */
};

/* EN: Bounded copied report. Coordinates refer to the first authored frame.
 * RU: Ограниченная копия отчёта. Координаты относятся к первому кадру исходника. */
typedef struct DvmScriptError
{
    int line;                    /* One-based, zero if absent. */
    long offset;                 /* Original UTF-8 byte offset, or -1. */
    size_t length;               /* Byte span at offset for compiler failures. */
    int column;                  /* Zero-based source column, or -1. */
    int end_column;              /* Exclusive column on the same line, or -1. */
    char path[DVM_NS_PATH_LIMIT]; /* Canonical logical file, never a temp image. */
    char note[512];              /* Plain compiler/exception message. */
    char trace[4096];             /* Textual runtime stack, including the exception. */
    int kind;                    /* Diagnostic or shell editor request. */
} DvmScriptError;


/* [GC:] EN: Compile a borrowed .bs path in the current Dis namespace with
 * symbols. Return one owned uncached interpreter module or NULL and set %r.
 * May block only the requesting resident on native source I/O.
 * RU: Собрать заимствованный .bs из пространства имён Dis с символами.
 * Вернуть свой интерпретируемый модуль без кэша либо NULL и установить %r.
 * При вводе-выводе ждёт только вызывающая задача. */
struct Module *dvm_script_load(char *path);

/* [GC:] EN: Copy fault frames up to the selected handler frame. A NULL target
 * means unhandled. The ACTIVE owner alone borrows its stack and module roots.
 * RU: Скопировать кадры до обработчика. NULL означает отсутствие обработчика.
 * Стек и корни модуля заимствует только активная задача. */
void dvm_script_capture(const char *error, const void *target);

/* EN: Set the hosted IDE's unhandled traceback policy before loading its entry.
 * RU: Настроить вывод необработанных ошибок IDE до загрузки её точки входа. */
void dvm_script_ide_trace_start(const char *entry);

/* EN: Read that immutable policy after startup. / Прочитать неизменяемую настройку после запуска. */
int dvm_script_ide_trace_enabled(void);

/* EN: Publish and print the active owner's captured traceback once. Return
 * one if the failure belonged to script code and may retire independently.
 * RU: Опубликовать и напечатать стек активной задачи один раз. Вернуть
 * один, если сбой скрипта допускает завершение его отдельной задачи. */
int dvm_script_report(void);

/* EN: Consume the module's private symbol map. Safe on NULL.
 * RU: Освободить таблицу символов модуля. NULL допустим. */
void dvm_script_symbols_free(struct SblMap *symbols);

/* EN: Copy report into the current launch's bounded inbox and wake readers.
 * RU: Скопировать отчёт в очередь текущей области и разбудить читателей. */
void dvm_script_publish(const DvmScriptError *report);

/* EN: Register the builtin before guest entry. / RU: Зарегистрировать встроенный модуль. */
void dvm_script_initialize(void);
#endif
