/* VM-independent C99 compiler service; only copied bytes cross into a VM. */
#ifndef DVM_COMPILER_ENGINE_H
#define DVM_COMPILER_ENGINE_H
#include <stddef.h>

#ifdef __cplusplus
extern "C"
{
#endif

#define DVM_COMPILER_MAX_SOURCE 65536U   /* Exact input byte budget. */
#define DVM_COMPILER_MAX_RESULT 2097152U /* Independent artifact/debug output budgets. */
#define DVM_COMPILER_MAX_PATH 4096U     /* Includes the diagnostic path terminator. */
#define DVM_COMPILER_TARGET_SWF 3       /* Complete SWF linked from the selected source. */
#define DVM_COMPILER_TARGET_ACTIONS 4   /* Optional AS2 View to a standard AVM1 action block. */
#define DVM_COMPILER_TARGET_DEBUG_ACTIONS 5 /* AVM1 actions with private debugger marks. */
#define DVM_COMPILER_MAX_FRAME_SOURCE 8192U /* UTF-8 bytes per timeline script. */
#define DVM_COMPILER_MAX_FRAME_ACTIONS 32767U /* Bytes per compiled frame action, including End. */


/* Returned stage; numeric values match the public Fircompiler module contract. */
typedef enum
{
    DVM_COMPILE_OK,       /* Complete independently owned outputs. */
    DVM_COMPILE_INVALID,  /* Invalid options or source representation. */
    DVM_COMPILE_SOURCE,   /* Located source syntax/semantic rejection. */
    DVM_COMPILE_VERIFY,   /* FIR parse, verification or optimization rejection. */
    DVM_COMPILE_BACKEND,  /* Selected object, Dis or linker rejection. */
    DVM_COMPILE_RESOURCE, /* Allocation, staging or output I/O failure. */
    DVM_COMPILE_LIMIT     /* Input/output size exceeds the service budget. */
} DvmCompileStage;


/* Caller-owned result. Initialize through dvm_compile; release with dispose.
 * Buffers contain exact byte counts, never borrowed parser/VM storage. */
typedef struct
{
    DvmCompileStage stage;   /* First failed stage or OK. */
    unsigned char *artifact; /* Owned FIR/Dis/SWF or AVM1 action bytes, NULL after failure. */
    size_t artifact_size;    /* Exact artifact bytes. */
    unsigned char *debug;    /* Owned debug bytes, FIRDBG1 from dvm_compile. */
    size_t debug_size;       /* Exact debug bytes. */
    char message[512];       /* Copied plain diagnostic, always terminated. */
    int kind;                /* Public FirSourceDiagnosticKind, zero for non-source failures. */
    int line;                /* One-based source line or zero when absent. */
    long offset;             /* Zero-based UTF-8 source byte offset, -1 when absent. */
    size_t length;           /* Exact source span bytes, zero when absent. */
    char file[DVM_COMPILER_MAX_PATH]; /* Other diagnostic source, empty for the main file. */
    char note[512];           /* First located diagnostic without path and include trace. */
} DvmCompileOutput;


/* Compile borrowed bytes with language=1..4, target=1 Dis/2 FIR/3 SWF/4 Actions,
 * or 7 SWF9 for a standalone AS3 script or document, and optimize=0/1.
 * Initialize output after releasing any previous result. Blocking/serialized: our source parser
 * is process-global. No VM, filesystem publication, subprocess or callback occurs. */
void dvm_compile(
    int language, int target, int optimize, const unsigned char *source, size_t size, DvmCompileOutput *output);

/* EN: Compile borrowed AS1/AS2 bytes as one numbered AVM1 debugger unit.
 * RU: Собрать заимствованные байты AS1/AS2 как нумерованную единицу отладки AVM1. */
void dvm_compile_debug_actions(int language, const unsigned char *, size_t, unsigned unit, DvmCompileOutput *);


#define DVM_AS3_MAX_UNITS 160U /* Entry and named inputs, including the desktop modules. */
#define DVM_AS3_LIST_SOURCES 3 /* Copy selected project paths without debug lines. */
#define DVM_AS3_DEBUG_SCENE 2 /* Emit source locations for generated scenes' authored bodies. */
#define DVM_AS3_SWC_LIMIT (4U * 1024U * 1024U) /* Counted SWC archive bytes. */


/* EN: Borrow one immutable source or library snapshot for an AS3 build.
 * RU: Заимствовать снимок исходника или библиотеки для сборки AS3. */
typedef struct
{
    const char *path;           /* Logical UTF-8 path, terminated with zero. */
    const unsigned char *data; /* Counted bytes, never retained. */
    size_t size;                /* Exact source or archive length. */
} DvmAs3Input;


/* EN: Compile sources[0] as the entry script or document class and later AS3 units as package functions.
 * Borrow count distinct snapshots and link transitive imports, code-only SWCs and the matching SWLP1 plan.
 * optimize is 0 or 1. debug=1 writes all ABC positions. DVM_AS3_DEBUG_SCENE
 * limits positions to authored bodies in a generated SWLP1 scene with optimize=0.
 * No filesystem reads, output on success only, caller releases
 * it with dvm_compile_dispose. Serialize with the other FIR source entries.
 * RU: Скомпилировать sources[0] как скрипт запуска или класс документа, остальные
 * исходники AS3 как функции пакетов. Заимствовать count разных снимков, связать
 * транзитивные импорты, SWC с кодом и подходящий план SWLP1. optimize равен 0 или 1.
 * debug=1 записывает все позиции ABC. DVM_AS3_DEBUG_SCENE ограничивает позиции
 * пользовательскими телами в созданной сцене SWLP1 с optimize=0.
 * Файлы не читаются, вывод только при успехе.
 * Владелец освобождает его через dvm_compile_dispose. Вызовы FIR последовательны. */
void dvm_compile_as3_project(const DvmAs3Input *sources, size_t count, int optimize,
    int debug, DvmCompileOutput *output);

/* EN: Resolve an exact dependency name from the entry's source root. Return 1
 * with a snapshot borrowed through the build, 0 for absent or -1 on I/O failure.
 * RU: Найти полное имя зависимости от корня исходников. Вернуть 1 со снимком,
 * заимствуемым до конца сборки, 0 при отсутствии или -1 при ошибке чтения. */
typedef int (*DvmAs3Resolve)(void *user, const char *entry, const char *name, DvmAs3Input *source);


/* EN: Compile as above and resolve otherwise missing declarations through
 * resolve. The callback runs between parser invocations and owns its snapshots.
 * RU: Выполнить ту же сборку и найти недостающие объявления через resolve.
 * Вызов происходит между разборами. Снимки принадлежат вызывающей стороне. */
void dvm_compile_as3_project_sources(const DvmAs3Input *sources, size_t count, int optimize,
    int debug, DvmAs3Resolve resolve, void *user, DvmCompileOutput *output);


/* EN: Explicit AS3 output container, independent of the linker header.
 * RU: Явный контейнер AS3 без зависимости от заголовка линкера. */
typedef enum
{
    DVM_AS3_FWS = 0, /* Uncompressed / Без сжатия. */
    DVM_AS3_CWS = 1, /* zlib / zlib. */
    DVM_AS3_ZWS = 2, /* Raw LZMA1, SWF13..43 / LZMA1, SWF13..43. */
    DVM_AS3_AIR_FWS = 16, /* AIR SWF44/50/51 uncompressed / AIR без сжатия. */
    DVM_AS3_AIR_CWS = 17  /* AIR SWF44/50/51 zlib / AIR с zlib. */
} DvmAs3Encoding;


/* EN: Player container bounds. AIR has three explicit targets.
 * RU: Границы Player. Для AIR предусмотрены три явные версии. */
#define DVM_AS3_TARGET_MIN 9
#define DVM_AS3_TARGET_MAX 43
#define DVM_AS3_TARGET_ZWS_MIN 13


/* EN: Query the exact output capability of this linked SDK. No parser or VM.
 * RU: Запросить возможность вывода связанного SDK. Без парсера и VM. */
int dvm_as3_target_available(unsigned swf_version, DvmAs3Encoding encoding);


/* EN: Return the existing runtime gate for an exact canonical dotted name,
 * or zero when no post-FP9 class gate is recorded. This is not a support claim.
 * RU: Вернуть порог runtime для точного имени с точками либо 0, если порог
 * класса после FP9 не записан. Это не гарантия реализации. */
unsigned dvm_as3_native_profile_minimum(const char *qualified_name);


/* EN: Same snapshots, debug and ownership contract, Player SWF9..43 or AIR SWF44/50/51.
 * Reject invalid target/encoding and unavailable ZWS before parser/resolver.
 * This sets the container, not the native AS3 member compatibility catalogue.
 * RU: Тот же договор снимков, отладки и владения, Player SWF9..43 или AIR SWF44/50/51.
 * Отказ неверной версии/формата и недоступного ZWS до парсера/resolver.
 * Выбирает контейнер, а не каталог совместимости нативных членов AS3. */
void dvm_compile_as3_project_ex(const DvmAs3Input *sources, size_t count, int optimize,
    int debug, unsigned swf_version, DvmAs3Encoding encoding, DvmCompileOutput *output);

void dvm_compile_as3_project_sources_ex(const DvmAs3Input *sources, size_t count, int optimize,
    int debug, unsigned swf_version, DvmAs3Encoding encoding,
    DvmAs3Resolve resolve, void *user, DvmCompileOutput *output);


/* EN: Compile one ActionScript source with SWD for AVM1 or embedded positions for AVM2.
 * RU: Скомпилировать файл ActionScript с SWD для AVM1 или позициями в ABC для AVM2. */
#define DVM_COMPILER_TARGET_DEBUG_SWF 6 /* Separate movie and symbol outputs. */
#define DVM_COMPILER_TARGET_SWF9 7     /* Native AS3 in an AVM2 movie. */
#define DVM_COMPILER_TARGET_PROJECT_SOURCES 9 /* SWF9 with selected source paths. */
#define DVM_COMPILER_TARGET_DEBUG_SCENE 8 /* AS3 project with authored scene source positions. */
void dvm_compile_debug_swf(int language, const unsigned char *source, size_t size, DvmCompileOutput *output);


/* EN: Replace output's owned FWS and FIR debug bytes with a matched FWS/SWD pair.
 * RU: Заменить FWS и диагностические байты FIR в output парой FWS/SWD. */
int dvm_link_source_symbols(const unsigned char *source, size_t size, DvmCompileOutput *output);


#define DVM_SCENE_BOUNDS 2 /* Measure path instead of linking a movie. / Измерение контура. */
#define DVM_SCENE_DEBUG 3  /* Link FWS and SWD for this manifest. / Сборка FWS и SWD. */
#define DVM_SCENE_PLAN_LIMIT (32U * 1024U * 1024U) /* Copied SWLP1 byte budget. / Бюджет плана SWLP1. */


/* EN: Process borrowed plan/size into zeroed output. Modes 0/1 link FWS/CWS,
 * mode 2 returns four space-separated control-point bounds in pixels.
 * On failure leave stage unchanged and set message. No path, locks or subprocess.
 * RU: Обработать plan/size в пустой output. Режимы 0/1 собирают FWS/CWS,
 * режим 2 возвращает четыре координаты рамки в пикселях через пробел.
 * При отказе сохранить stage и заполнить message. Без файлов и блокировок. */
void dvm_link_scene(const unsigned char *plan, size_t size, int mode, DvmCompileOutput *output);


/* Release owned output buffers, zero extents and clear pointers. output may be
 * NULL; repeated disposal is safe. Does not own/close caller input bytes. */
void dvm_compile_dispose(DvmCompileOutput *output);
#ifdef __cplusplus
}
#endif
#endif
