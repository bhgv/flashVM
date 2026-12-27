/* Copyright (c) 2026 bhgv
 * EN: Immutable, bounded Pixel Bender bytecode record inspection; not an evaluator.
 * RU: Неизменяемый ограниченный просмотр записей Pixel Bender; не исполнитель.
 */

#ifndef FVM_PBJ_H
#define FVM_PBJ_H

#include "flashvm/flashvm.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FVM_PBJ_MAX_BYTES 1048576UL     /* EN: Input-byte limit; RU: предел байтов входа. */
#define FVM_PBJ_MAX_RECORDS 65536UL    /* EN: Record limit; RU: предел записей. */
#define FVM_PBJ_MAX_NESTING 64         /* EN: IF nesting; RU: глубина IF. */
#define FVM_PBJ_MAX_NAME_BYTES 4096    /* EN: Name/key limit; RU: предел имени/ключа. */
#define FVM_PBJ_NO_OWNER ((size_t)-1)  /* EN: No parameter owner; RU: нет параметра-владельца. */

#define FVM_PBJ_OP_NOP 0x00            /* EN: Unresolved NOP width; RU: спорная длина NOP. */
#define FVM_PBJ_OP_ADD 0x01            /* EN: First arithmetic opcode; RU: начало арифметики. */
#define FVM_PBJ_OP_SAMPLE_NEAREST 0x30 /* EN: Nearest sample; RU: ближайший отсчёт. */
#define FVM_PBJ_OP_SAMPLE_LINEAR 0x31  /* EN: Linear sample; RU: линейный отсчёт. */
#define FVM_PBJ_OP_LOAD 0x32           /* EN: Immediate load; RU: загрузка константы. */
#define FVM_PBJ_OP_SELECT 0x33         /* EN: Conditional selection; RU: условный выбор. */
#define FVM_PBJ_OP_IF 0x34             /* EN: Conditional block; RU: условный блок. */
#define FVM_PBJ_OP_ELSE 0x35           /* EN: Alternate branch; RU: альтернативная ветвь. */
#define FVM_PBJ_OP_ENDIF 0x36          /* EN: Block end; RU: конец блока. */
#define FVM_PBJ_OP_BOOL_ALL 0x3e       /* EN: Last known opcode; RU: последний известный код. */
#define FVM_PBJ_OP_META1 0xa0          /* EN: Metadata variant 1; RU: метаданные вида 1. */
#define FVM_PBJ_OP_PARAMETER 0xa1      /* EN: Register parameter; RU: параметр-регистр. */
#define FVM_PBJ_OP_META2 0xa2          /* EN: Metadata variant 2; RU: метаданные вида 2. */
#define FVM_PBJ_OP_TEXTURE 0xa3        /* EN: Texture parameter; RU: параметр-текстура. */
#define FVM_PBJ_OP_NAME 0xa4           /* EN: Program name; RU: имя программы. */
#define FVM_PBJ_OP_VERSION 0xa5        /* EN: Wire version; RU: версия формата. */


/* EN: Owned immutable program; released once by its owner.
  * RU: Неизменяемая программа во владении вызывающего; освобождается один раз.
  */
typedef struct FVM_Pbj FVM_Pbj;


/* EN: Borrowed view of one complete record; bytes/name live as long as program.
 * RU: Заимствованное представление записи; bytes/name действительны до освобождения программы.
 */
typedef struct FVM_PbjRecord {
    size_t offset;                 /* EN: Byte offset in input; RU: смещение во входе. */
    size_t size;                   /* EN: Entire record length; RU: полная длина записи. */
    unsigned int opcode;           /* EN: Wire opcode; RU: код операции. */
    const unsigned char *bytes;    /* EN: Includes opcode; RU: включает код операции. */
    const unsigned char *name;     /* EN: Name/key or NULL; RU: имя/ключ или NULL. */
    size_t name_size;              /* EN: Bytes, excluding NUL; RU: байты без NUL. */
    size_t owner_record;           /* EN: Metadata owner index or sentinel; RU: индекс владельца метаданных или маркер. */
} FVM_PbjRecord;


/* EN: Copy data (size bytes), structurally scan records and publish *out only on
 * success. No execution. error_offset optionally receives failing record start
 * or size for an incomplete block; unchanged on success and OOM. No shared mutable state; caller keeps input
 * valid during call. Release success with fvm_pbj_close.
 * RU: Копирует data (size байтов), проверяет структуру записей и заполняет *out
 * только при успехе. Не выполняет код. error_offset при наличии получает начало
 * ошибочной записи или size при незакрытом блоке; при успехе и нехватке памяти
 * не меняется. Нет общего изменяемого
 * состояния; вход должен оставаться доступным во время вызова.
 * При успехе освободить через fvm_pbj_close.
 */
FVM_API FVM_Result fvm_pbj_open(const unsigned char *data, size_t size,
                              FVM_Pbj **out, size_t *error_offset);


/* EN: More precise reason for rejected structural input; no new result codes.
 * RU: Уточнение причины отказа структурного разбора; без новых кодов результата. */
typedef enum FVM_PbjOpenIssue {
    FVM_PBJ_OPEN_OTHER = 0,     /* EN: Non-EOF rejection; RU: отказ не из-за конца данных. */
    FVM_PBJ_OPEN_TRUNCATED = 1  /* EN: Required record bytes absent; RU: нет необходимых байтов. */
} FVM_PbjOpenIssue;


/* EN: Same ownership, result codes and offset contract as fvm_pbj_open.
 * On rejected input optionally set issue to OTHER or TRUNCATED; leave it
 * unchanged on success, OOM or unsupported host byte width. No extra scan.
 * RU: Владение, коды и смещение как у fvm_pbj_open. При отказе по входу
 * необязательный issue получает OTHER или TRUNCATED; при успехе, нехватке
 * памяти или неподдерживаемой ширине байта не меняется. Без нового прохода. */
FVM_API FVM_Result fvm_pbj_open_diagnostic(const unsigned char *data, size_t size,
    FVM_Pbj **out, size_t *error_offset, FVM_PbjOpenIssue *issue);


/* EN: Preparation passes, each with a separate zero-based progress domain.
 * RU: Проходы подготовки, каждый со своей областью отсчёта от нуля. */
typedef enum FVM_PbjPrepareStage {
    FVM_PBJ_PREPARE_COUNT = 0,       /* EN: Structural count, bytes; RU: подсчёт записей, байты. */
    FVM_PBJ_PREPARE_FILL = 1,        /* EN: Directory fill, bytes; RU: заполнение каталога, байты. */
    FVM_PBJ_PREPARE_COMPILE = 2,     /* EN: Compile, records; RU: компиляция, записи. */
    FVM_PBJ_PREPARE_CHECK = 3,       /* EN: Padding eligibility, ops; RU: допуск дополнения, команды. */
    FVM_PBJ_PREPARE_FORWARD = 4,     /* EN: Padding provenance, ops; RU: происхождение, команды. */
    FVM_PBJ_PREPARE_BACKWARD = 5     /* EN: Reverse liveness, ops; RU: обратная живость, команды. */
} FVM_PbjPrepareStage;


/* EN: Before processing the indicated byte offset (scan) or completed item
 * count (compile/padding), return OK to continue or any other result to stop.
 * total is the input size or pass item count. Optional passes may end early.
 * opaque is borrowed only during the call; do not mutate inputs, output
 * slots or reenter the preparation. No final callback is guaranteed.
 * RU: Перед обработкой указанного байтового смещения (разбор) или числа
 * обработанных элементов (компиляция/дополнение) вернуть OK или любой отказ.
 * total — размер входа либо число элементов прохода. Проход может закончиться
 * раньше. opaque заимствован до возврата; не менять входы, выходные ячейки
 * и не входить повторно в подготовку. Конечный callback не гарантирован. */
typedef FVM_Result (*FVM_PbjPreparePoll)(void *opaque, FVM_PbjPrepareStage stage,
    size_t completed, size_t total);


/* EN: Same as diagnostic open, with optional per-record polling on both
 * scans. On callback refusal return its exact code, free private ownership
 * and leave out, error_offset and issue unchanged. Copying at most 1 MiB,
 * a single record and bounded final structural checks are not interrupted.
 * RU: Как диагностическое открытие с необязательным опросом перед каждой
 * записью обоих проходов. При отказе вернуть его точный код, освободить
 * частные данные, оставить out, error_offset и issue прежними. Копирование
 * до 1 МиБ, отдельная запись и конечные проверки структуры не прерываются. */
FVM_API FVM_Result fvm_pbj_open_diagnostic_poll(const unsigned char *data, size_t size,
    FVM_Pbj **out, size_t *error_offset, FVM_PbjOpenIssue *issue,
    FVM_PbjPreparePoll poll, void *opaque);


/* EN: Release owned program (NULL allowed); no concurrent reads may remain.
 * RU: Освободить программу (NULL допустим); параллельные чтения должны завершиться.
 */
FVM_API void fvm_pbj_close(FVM_Pbj *program);


/* EN: Count complete records in live program; NULL returns zero.
 * RU: Число полных записей живой программы; NULL возвращает ноль.
 */
FVM_API size_t fvm_pbj_record_count(const FVM_Pbj *program);


/* EN: Copy borrowed record view for zero-based index to out. On error out
 * remains unchanged; live immutable program may be read concurrently.
 * RU: Копирует заимствованное представление записи index (от нуля) в out.
 * При ошибке out не изменяется; живую неизменяемую программу можно читать параллельно.
 */
FVM_API FVM_Result fvm_pbj_record(const FVM_Pbj *program, size_t index,
                                FVM_PbjRecord *out);


/* EN: Validate the historical IF/SELECT bank contract on a live structurally
 * scanned program: integer condition, SELECT choices in destination bank.
 * Read only the register bank bits, not lane padding or other semantics.
 * No allocation or mutation. Invalid bank or NULL returns INVALID_ARGUMENT.
 * RU: Проверить историческое правило банков IF/SELECT на живой структурно
 * разобранной программе: целое условие, варианты SELECT в банке назначения.
 * Читать лишь биты банков, не заполнение каналов и прочую семантику.
 * Без выделения и изменения. Неверный банк или NULL — INVALID_ARGUMENT.
 */
FVM_API FVM_Result fvm_pbj_validate_control_banks(const FVM_Pbj *program);

#ifdef __cplusplus
}
#endif

#endif
