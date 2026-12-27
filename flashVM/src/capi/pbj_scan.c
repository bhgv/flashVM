/* Copyright (c) 2026 bhgv
 * EN: Decode PBJ record boundaries without host-endian casts, execution, or recursion.
 * RU: Декодирование границ записей PBJ без приведений порядка байтов, исполнения и рекурсии.
 */

#include <string.h>
#include "pbj_private.h"
#include "flashvm/pbj_info.h"

#define PBJ_FLOAT_FIRST 0x01         /* EN: Scalar float; RU: скаляр float. */
#define PBJ_FLOAT_LAST 0x04          /* EN: Four floats; RU: четыре float. */
#define PBJ_MATRIX_FIRST 0x05        /* EN: Matrix 2x2; RU: матрица 2x2. */
#define PBJ_MATRIX_LAST 0x07         /* EN: Matrix 4x4; RU: матрица 4x4. */
#define PBJ_INT_FIRST 0x08           /* EN: Scalar int; RU: скаляр int. */
#define PBJ_INT_LAST 0x0b            /* EN: Four ints; RU: четыре int. */
#define PBJ_STRING 0x0c              /* EN: Zero-terminated string; RU: строка с NUL. */
#define PBJ_BOOL_FIRST 0x0d          /* EN: Scalar bool; RU: скаляр bool. */
#define PBJ_BOOL_LAST 0x10           /* EN: Four bools; RU: четыре bool. */
#define PBJ_MASK_CHANNELS 0x0f        /* EN: Vector channels; RU: каналы вектора. */
#define PBJ_FLOAT_BYTES 4            /* EN: Wire float width; RU: длина float в формате. */
#define PBJ_INT_BYTES 2              /* EN: Metadata integer width; RU: длина int в метаданных. */
#define PBJ_VERSION_BYTES 4          /* EN: Version field width; RU: длина поля версии. */
#define PBJ_REG_PARAM_BYTES 5        /* EN: Qualifier/type/register/mask; RU: поля параметра. */
#define PBJ_TEXTURE_PARAM_BYTES 2    /* EN: Index/channel count; RU: индекс/число каналов. */
#define PBJ_INSTRUCTION_BYTES 8      /* EN: Usual instruction length; RU: обычная длина команды. */
#define PBJ_SELECT_BYTES 16          /* EN: SELECT instruction length; RU: длина SELECT. */
#define PBJ_TEXTURE_COUNT 256        /* EN: One-byte index space; RU: пространство байтового индекса. */
#define PBJ_MAX_CHANNELS 4           /* EN: Texture channels; RU: каналы текстуры. */


/* EN: Bounded scan state. Arrays hold small bookkeeping only, not shader data.
 * RU: Ограниченное состояние разбора; массивы только для учёта, а не для данных шейдера.
 */
typedef struct PbjScan {
    const unsigned char *data;                  /* EN: Borrowed input; RU: вход без владения. */
    size_t size;                                /* EN: Byte extent; RU: длина входа. */
    size_t pos;                                 /* EN: Next byte; RU: следующий байт. */
    size_t owner;                               /* EN: Last parameter record; RU: последний параметр. */
    size_t depth;                               /* EN: Open IFs; RU: открытые IF. */
    int truncated;                             /* EN: Read reached EOF; RU: чтение вышло за конец. */
    unsigned char seen_else[FVM_PBJ_MAX_NESTING]; /* EN: ELSE flags; RU: признаки ELSE. */
    unsigned char textures[PBJ_TEXTURE_COUNT];  /* EN: Declared indices; RU: объявленные индексы. */
    size_t sample_offsets[PBJ_TEXTURE_COUNT];    /* EN: First use per texture or sentinel; RU: первое использование текстуры или маркер. */
} PbjScan;


/* EN: Consume n bytes of scan; optionally provide their start through bytes.
 * RU: Потребить n байтов scan; при необходимости вернуть их начало через bytes.
 */
static int pbj_take(PbjScan *scan, size_t n, const unsigned char **bytes)
{
    if (n > scan->size - scan->pos) {
        scan->truncated = 1;
        return 0;
    }
    if (bytes != NULL) {
        *bytes = scan->data + scan->pos;
    }
    scan->pos += n;
    return 1;
}


/* EN: Consume a bounded NUL-terminated byte string. Return view and length
 * excluding the delimiter through optional start/length.
 * RU: Потребить ограниченную строку байтов до NUL; вернуть начало и длину
 * без разделителя через необязательные start/length.
 */
static int pbj_string(PbjScan *scan, size_t limit,
                      const unsigned char **start, size_t *length)
{
    const unsigned char *first;
    const unsigned char *end;
    size_t available;
    size_t n;

    first = scan->data + scan->pos;
    available = scan->size - scan->pos;
    if (available > limit) {
        available = limit + 1;
    }
    end = (const unsigned char *)memchr(first, 0, available);
    if (end == NULL) {
        /* EN: More bytes could complete the name only below its length limit.
         * RU: Новые байты могут завершить имя лишь до предела его длины. */
        scan->truncated = available <= limit;
        return 0;
    }
    n = (size_t)(end - first);
    if (start != NULL) {
        *start = first;
    }
    if (length != NULL) {
        *length = n;
    }
    scan->pos += n + 1;
    return 1;
}


/* EN: Derive width of a known non-string metadata type; zero means unknown
 * or string, which the caller handles separately.
 * RU: Вычислить длину известного нестрокового типа метаданных; ноль означает
 * неизвестный тип или строку, обрабатываемую отдельно.
 */
static size_t pbj_value_size(unsigned int type)
{
    unsigned int side;

    if (type >= PBJ_FLOAT_FIRST && type <= PBJ_FLOAT_LAST) {
        return (type - PBJ_FLOAT_FIRST + 1) * PBJ_FLOAT_BYTES;
    }
    if (type >= PBJ_MATRIX_FIRST && type <= PBJ_MATRIX_LAST) {
        side = type - PBJ_MATRIX_FIRST + 2;
        return side * side * PBJ_FLOAT_BYTES;
    }
    if (type >= PBJ_INT_FIRST && type <= PBJ_INT_LAST) {
        return (type - PBJ_INT_FIRST + 1) * PBJ_INT_BYTES;
    }
    if (type >= PBJ_BOOL_FIRST && type <= PBJ_BOOL_LAST) {
        return (type - PBJ_BOOL_FIRST + 1) * PBJ_INT_BYTES;
    }
    return 0;
}


/* EN: Decode one metadata key and its complete typed payload; view owns no
 * memory and uses the most recent parameter index as owner.
 * RU: Разобрать ключ и полное типизированное значение метаданных; view
 * заимствует память, владельцем считается последний параметр.
 */
static FVM_Result pbj_metadata(PbjScan *scan, FVM_PbjRecord *view)
{
    const unsigned char *type;
    size_t bytes;

    if (!pbj_take(scan, 1, &type)) {
        return FVM_INVALID_ARGUMENT;
    }
    if (*type != PBJ_STRING && pbj_value_size(*type) == 0) {
        return FVM_UNSUPPORTED;
    }
    if (!pbj_string(scan, FVM_PBJ_MAX_NAME_BYTES, &view->name, &view->name_size)) {
        return FVM_INVALID_ARGUMENT;
    }
    view->owner_record = scan->owner;
    if (*type == PBJ_STRING) {
        if (!pbj_string(scan, scan->size, NULL, NULL)) {
            return FVM_INVALID_ARGUMENT;
        }
    } else {
        bytes = pbj_value_size(*type);
        if (!pbj_take(scan, bytes, NULL)) {
            return FVM_INVALID_ARGUMENT;
        }
    }
    return FVM_OK;
}


/* EN: Consume a register or texture declaration, including its name.
 * Associate following metadata with index; reject invalid basic qualifiers
 * and texture declarations. Register semantics remain a later pass.
 * RU: Потребить объявление регистра или текстуры, включая имя. Связать
 * следующие метаданные с index; отвергнуть неверные квалификаторы и текстуры.
 * Семантика регистров проверяется будущим проходом.
 */
static FVM_Result pbj_parameter(PbjScan *scan, size_t index, FVM_PbjRecord *view)
{
    const unsigned char *fields;
    unsigned int type;
    unsigned int mask;
    unsigned int texture;

    if (view->opcode == FVM_PBJ_OP_PARAMETER) {
        if (!pbj_take(scan, PBJ_REG_PARAM_BYTES, &fields)) {
            return FVM_INVALID_ARGUMENT;
        }
        /* EN: Every qualifier byte is admitted; typed introspection maps
         * only 2 to output, preserving the original record bytes.
         * RU: Допустим любой байт квалификатора; типизированный API считает
         * выходом лишь 2, сохраняя исходные байты записи. */
        type = fields[1];
        if (pbj_value_size(type) == 0) {
            return FVM_UNSUPPORTED;
        }
        mask = fields[4];
        if (type >= PBJ_MATRIX_FIRST && type <= PBJ_MATRIX_LAST) {
            if (mask != type - PBJ_MATRIX_FIRST + 2) {
                return FVM_INVALID_ARGUMENT;
            }
        } else if (mask == 0 || (mask & ~PBJ_MASK_CHANNELS) != 0) {
            return FVM_INVALID_ARGUMENT;
        }
    } else {
        if (!pbj_take(scan, PBJ_TEXTURE_PARAM_BYTES, &fields)) {
            return FVM_INVALID_ARGUMENT;
        }
        texture = fields[0];
        if (fields[1] == 0 || fields[1] > PBJ_MAX_CHANNELS || scan->textures[texture]) {
            return FVM_INVALID_ARGUMENT;
        }
        scan->textures[texture] = 1;
    }
    if (!pbj_string(scan, FVM_PBJ_MAX_NAME_BYTES, &view->name, &view->name_size)) {
        return FVM_INVALID_ARGUMENT;
    }
    scan->owner = index;
    return FVM_OK;
}


/* EN: Read a counted program name or fixed version record. Name is a raw
 * counted view, not a NUL-terminated or validated Unicode string.
 * RU: Прочитать имя программы с длиной или фиксированную запись версии.
 * Имя — сырое представление с длиной, не строка с NUL или проверенный Unicode.
 */
static FVM_Result pbj_header(PbjScan *scan, FVM_PbjRecord *view)
{
    const unsigned char *length;

    if (view->opcode == FVM_PBJ_OP_VERSION) {
        return pbj_take(scan, PBJ_VERSION_BYTES, NULL) ? FVM_OK : FVM_INVALID_ARGUMENT;
    }
    if (!pbj_take(scan, 2, &length)) {
        return FVM_INVALID_ARGUMENT;
    }
    view->name_size = (size_t)length[0] | ((size_t)length[1] << 8);
    if (view->name_size > FVM_PBJ_MAX_NAME_BYTES ||
        !pbj_take(scan, view->name_size, &view->name)) {
        return FVM_INVALID_ARGUMENT;
    }
    return FVM_OK;
}


/* EN: Consume a known instruction and check structured control nesting.
 * Keep raw operand/padding bytes; do not execute or assert register validity.
 * RU: Потребить известную команду и проверить вложенность управления.
 * Сохранить сырые операнды/заполнение; не исполнять и не обещать проверку регистров.
 */
static FVM_Result pbj_instruction(PbjScan *scan, const FVM_PbjRecord *view)
{
    const unsigned char *body;
    size_t length;
    unsigned int op;
    unsigned int texture;

    op = view->opcode;
    if (op < FVM_PBJ_OP_ADD || op > FVM_PBJ_OP_BOOL_ALL) {
        /* EN: The historical one-byte NOP fixture fails at EOF. Do not
         * guess a complete NOP width (public encoders disagree).
         * RU: Историческая однобайтовая NOP завершается EOF. Не угадывать
         * длину полной NOP (публичные кодировщики расходятся). */
        if (op == FVM_PBJ_OP_NOP && scan->pos == scan->size) {
            scan->truncated = 1;
        }
        return FVM_UNSUPPORTED;
    }

    length = op == FVM_PBJ_OP_SELECT ? PBJ_SELECT_BYTES : PBJ_INSTRUCTION_BYTES;
    if (!pbj_take(scan, length - 1, &body)) {
        return FVM_INVALID_ARGUMENT;
    }
    if (op == FVM_PBJ_OP_IF) {
        if (scan->depth >= FVM_PBJ_MAX_NESTING) {
            return FVM_INVALID_ARGUMENT;
        }
        scan->seen_else[scan->depth] = 0;
        ++scan->depth;
    } else if (op == FVM_PBJ_OP_ELSE) {
        if (scan->depth == 0 || scan->seen_else[scan->depth - 1]) {
            return FVM_INVALID_ARGUMENT;
        }
        scan->seen_else[scan->depth - 1] = 1;
    } else if (op == FVM_PBJ_OP_ENDIF) {
        if (scan->depth == 0) {
            return FVM_INVALID_ARGUMENT;
        }
        --scan->depth;
    } else if (op == FVM_PBJ_OP_SAMPLE_NEAREST || op == FVM_PBJ_OP_SAMPLE_LINEAR) {
        texture = body[length - 2];
        if (scan->sample_offsets[texture] == FVM_PBJ_NO_OWNER) {
            scan->sample_offsets[texture] = view->offset;
        }
    }
    return FVM_OK;
}


/* EN: Traverse input data/size once, optionally fill records up to capacity,
 * and report count only on success. error_offset receives failing record
 * start, end-of-input for incomplete blocks, or first sample of an unresolved
 * texture references. No output published to callers until owner succeeds.
 * RU: Пройти data/size один раз, при необходимости заполнить до capacity
 * записей; count только при успехе. error_offset — начало ошибочной записи,
 * конец входа при незакрытых блоках или первый sample неизвестной текстуры.
 * До успеха объекта владения выход не публикуется.
 */
FVM_Result fvm_pbj_scan(const unsigned char *data, size_t size,
                        FVM_PbjRecord *records, size_t capacity,
                        size_t *count, size_t *error_offset, FVM_PbjOpenIssue *issue,
                        FVM_PbjPreparePoll poll, void *opaque, int *refused,
                        FVM_PbjDirectorySummary *summary)
{
    PbjScan scan;
    FVM_PbjDirectorySummary result_summary;
    FVM_PbjRecord view;
    FVM_Result result;
    size_t index;
    size_t unresolved;
    unsigned int texture;

    *issue = FVM_PBJ_OPEN_OTHER;
    result_summary.last_output = FVM_PBJ_NO_OWNER;
    result_summary.control_status = FVM_OK;
    memset(&scan, 0, sizeof(scan));
    scan.data = data;
    scan.size = size;
    scan.owner = FVM_PBJ_NO_OWNER;
    for (texture = 0; texture < PBJ_TEXTURE_COUNT; ++texture) {
        scan.sample_offsets[texture] = FVM_PBJ_NO_OWNER;
    }
    index = 0;

    while (scan.pos < scan.size) {
        if (poll != NULL) {
            result = poll(opaque, records == NULL ? FVM_PBJ_PREPARE_COUNT : FVM_PBJ_PREPARE_FILL,
                scan.pos, scan.size);
            if (result != FVM_OK) {
                *refused = 1;
                return result;
            }
        }
        view.name = NULL;
        view.name_size = 0;
        view.offset = scan.pos;
        view.bytes = data + scan.pos;
        view.opcode = data[scan.pos++];
        view.owner_record = FVM_PBJ_NO_OWNER;
        *error_offset = view.offset;
        if (index >= FVM_PBJ_MAX_RECORDS || (records != NULL && index >= capacity)) {
            return FVM_INVALID_ARGUMENT;
        }

        if (view.opcode == FVM_PBJ_OP_META1 || view.opcode == FVM_PBJ_OP_META2) {
            result = pbj_metadata(&scan, &view);
        } else if (view.opcode == FVM_PBJ_OP_PARAMETER || view.opcode == FVM_PBJ_OP_TEXTURE) {
            result = pbj_parameter(&scan, index, &view);
        } else if (view.opcode == FVM_PBJ_OP_NAME || view.opcode == FVM_PBJ_OP_VERSION) {
            result = pbj_header(&scan, &view);
        } else {
            result = pbj_instruction(&scan, &view);
        }
        if (result != FVM_OK) {
            if (scan.truncated) {
                *issue = FVM_PBJ_OPEN_TRUNCATED;
            }
            return result;
        }
        view.size = scan.pos - view.offset;
        if (records != NULL) {
            records[index] = view;
        }
        /* EN: These derived results never refuse structural admission.
         * RU: Эти производные результаты не отклоняют структурный разбор. */
        if (summary != NULL) {
            if (view.opcode == FVM_PBJ_OP_PARAMETER &&
                view.bytes[1] == FVM_PBJ_PARAMETER_OUTPUT) {
                result_summary.last_output = index;
            }
            if (result_summary.control_status == FVM_OK) {
                result_summary.control_status = fvm_pbj_control_record(&view);
            }
        }
        ++index;
    }
    if (scan.depth != 0) {
        *error_offset = size;
        return FVM_INVALID_ARGUMENT;
    }
    unresolved = FVM_PBJ_NO_OWNER;
    for (texture = 0; texture < PBJ_TEXTURE_COUNT; ++texture) {
        if (!scan.textures[texture] && scan.sample_offsets[texture] < unresolved) {
            unresolved = scan.sample_offsets[texture];
        }
    }
    if (unresolved != FVM_PBJ_NO_OWNER) {
        *error_offset = unresolved;
        return FVM_INVALID_ARGUMENT;
    }
    *count = index;
    if (summary != NULL) {
        *summary = result_summary;
    }
    return FVM_OK;
}
