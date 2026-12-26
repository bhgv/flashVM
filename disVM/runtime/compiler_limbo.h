/* Copyright (c) 2026 bhgv
 * EN: Native parts of the named Limbo build, sharing the Dis compiler result.
 * RU: Нативная сборка именованного Limbo-исходника с общим результатом компилятора.
 */
#ifndef DVM_COMPILER_LIMBO_H
#define DVM_COMPILER_LIMBO_H
#include "../compiler/compiler_engine.h"
#include "vfs/namespace.h"


/* EN: Native-owned copy of one canonical source path and its editor bytes.
 * RU: Нативная копия канонического пути и байтов одного буфера редактора. */
typedef struct DvmCompilerSource
{
    char *path;           /* Canonical absolute logical path. */
    unsigned char *data;  /* Exact bytes, including an empty buffer. */
    size_t size;          /* Byte count of data. */
} DvmCompilerSource;


/* EN: Counted immutable overrides borrowed for one named compile.
 * RU: Именованные буферы, заимствованные на время одной сборки. */
typedef struct DvmCompilerSources
{
    DvmCompilerSource *files; /* Canonical, distinct override paths. */
    size_t count;            /* Number of live entries in files. */
} DvmCompilerSources;

typedef struct DvmLimboInputs
{
    DVM_Namespace *group;                 /* Borrowed namespace of the native compile request. */
    const char *path;                     /* Canonical absolute primary source. */
    const unsigned char *source;          /* Borrowed primary editor snapshot. */
    size_t size;                          /* Exact byte count of the primary source. */
    const DvmCompilerSources *overrides;  /* Optional immutable named editor buffers. */
} DvmLimboInputs;

/* EN: Match an exact lower-case .bs suffix in a borrowed logical filename.
 * RU: Проверить точное расширение .bs в заимствованном логическом имени. */
int dvm_limbo_script_path(const char *path);

/* EN: Read a source via the caller's frozen namespace and native wait. Use the
 * import directory when module is nonzero. On
 * success give caller an owned buffer and byte extent. Returns 1 on success,
 * 0 on absence and -1 on I/O failure, cancellation or size limit.
 * RU: Прочитать исходник в сохранённом namespace с native wait. Если module
 * ненулевой, искать от каталога импорта. При успехе
 * передать свой буфер и размер. Результат 1 при успехе, 0 при отсутствии,
 * -1 при I/O, отмене или превышении лимита. */
int dvm_limbo_source(DVM_Namespace *group, const char *path, int module, unsigned char **bytes, size_t *size);

/* EN: Take the same VFS snapshot with a caller-specific byte limit.
 * RU: Снять тот же снимок VFS с лимитом размера от вызывающей стороны. */
int dvm_compiler_source_read(DVM_Namespace *group, const char *path, int module, uint32_t limit,
    unsigned char **bytes, size_t *size);


/* EN: Compile a borrowed source snapshot at absolute logical path, with
 * optimize=0/1. Borrow the caller's pinned namespace for includes. Initialises
 * output with independently owned Dis/symbol bytes or a diagnostic. Blocks
 * outside managed admission, using only copied C bytes.
 * RU: Собрать снимок по абсолютному логическому path, optimize=0/1. Для include
 * использовать удержанный namespace caller. output получает собственные Dis
 * и символы либо диагностику. Блокирует вне допуска, на копиях в C. */
void dvm_compile_limbo(DVM_Namespace *group, const char *path, unsigned char *source,
                       size_t size, int optimize, const DvmCompilerSources *overrides, DvmCompileOutput *output);


/* EN: Compile a named AVM1 source with relative textual includes and editor overrides.
 * RU: Собрать именованный AVM1 с относительными include и буферами редактора. */
void dvm_compile_avm1(DVM_Namespace *group, const char *path, const unsigned char *source,
    size_t size, int language, int target, int optimize, const DvmCompilerSources *overrides,
    DvmCompileOutput *output);

/* EN: Copy one compiler input from the borrowed overlay and VFS.
 * RU: Скопировать вход компилятора из заимствованного overlay и VFS. */
uint32_t dvm_compile_limbo_read(void *owner, const char *path, unsigned char *bytes);

/* EN: Resolve one virtual standard include from the read-only packaged image.
 * RU: Разрешить виртуальный стандартный include из неизменяемого образа пакета. */
uint32_t dvm_compiler_sdk_read(const char *path, unsigned char *bytes);

struct DVM_Provider; /* Opaque owned directory returned by the SDK view. */

/* EN: Build an owned read-only directory from the same embedded SDK as the
 * compiler, with no host file opens. Return NULL on allocation or view failure.
 * RU: Собрать собственный каталог для чтения из того же встроенного SDK,
 * что использует компилятор, без открытия файлов ОС. При сбое вернуть NULL. */
struct DVM_Provider *dvm_compiler_sdk_view(void);
#endif
