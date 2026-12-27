/* Copyright (c) 2026 bhgv
 * EN: Build independent PBJ wire records in memory and exercise the C directory.
 * RU: Сформировать независимые записи PBJ в памяти и проверить каталог C API.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "flashvm/pbj.h"


/* EN: Return nonzero on failed test condition, with a specific label.
 * RU: Вернуть ненулевое значение при ошибке условия теста, с пояснением label.
 */
static int check(int condition, const char *label)
{
    if (!condition) {
        fprintf(stderr, "PBJ: %s\n", label);
        return 0;
    }
    return 1;
}


/* EN: Append one semantic opcode with a zeroed body of the indicated total width.
 * Caller provides enough capacity at dst/pos. Return next byte position.
 * RU: Добавить код операции с нулевым телом заданной полной длины.
 * Вызывающий обеспечивает ёмкость dst/pos. Вернуть следующее смещение.
 */
static size_t operation(unsigned char *dst, size_t pos, unsigned int op, size_t width)
{
    memset(dst + pos, 0, width);
    dst[pos] = (unsigned char)op;
    return pos + width;
}


/* EN: Append raw ASCII bytes and terminal NUL at dst/pos; return next offset.
 * RU: Добавить ASCII-байты и NUL в dst/pos; вернуть следующее смещение.
 */
static size_t name(unsigned char *dst, size_t pos, const char *value)
{
    size_t bytes;

    bytes = strlen(value) + 1;
    memcpy(dst + pos, value, bytes);
    return pos + bytes;
}


/* EN: Construct a small structural stream in dst (at least 256 bytes).
 * Include counted name, global/parameter metadata, a declaration, sample,
 * SELECT, nested conditionals and texture definition after first use.
 * RU: Сформировать структурный поток в dst (не менее 256 байтов).
 * Включить имя, метаданные, объявление, sample, SELECT, вложенные условия
 * и объявление текстуры после начала её использования.
 */
static size_t fixture(unsigned char *dst)
{
    size_t pos;
    size_t begin;

    pos = 0;
    dst[pos++] = FVM_PBJ_OP_NAME;
    dst[pos++] = 4;
    dst[pos++] = 0;
    memcpy(dst + pos, "demo", 4);
    pos += 4;

    dst[pos++] = FVM_PBJ_OP_VERSION;
    dst[pos++] = 1;
    memset(dst + pos, 0, 3);
    pos += 3;

    dst[pos++] = FVM_PBJ_OP_META1;
    dst[pos++] = 0x0c; /* EN: string; RU: строка. */
    pos = name(dst, pos, "label");
    pos = name(dst, pos, "fixture");

    dst[pos++] = FVM_PBJ_OP_PARAMETER;
    dst[pos++] = 2; /* EN: output; RU: выход. */
    dst[pos++] = 4; /* EN: float4; RU: float4. */
    dst[pos++] = 0;
    dst[pos++] = 0;
    dst[pos++] = 15; /* EN: RGBA mask; RU: маска RGBA. */
    pos = name(dst, pos, "color");

    dst[pos++] = FVM_PBJ_OP_META2;
    dst[pos++] = 0x07; /* EN: float4x4; RU: float4x4. */
    pos = name(dst, pos, "matrix");
    memset(dst + pos, 0, 64);
    pos += 64;

    pos = operation(dst, pos, FVM_PBJ_OP_IF, 8);
    pos = operation(dst, pos, FVM_PBJ_OP_IF, 8);
    pos = operation(dst, pos, FVM_PBJ_OP_SELECT, 16);
    pos = operation(dst, pos, FVM_PBJ_OP_ENDIF, 8);
    pos = operation(dst, pos, FVM_PBJ_OP_ELSE, 8);
    begin = pos;
    pos = operation(dst, pos, FVM_PBJ_OP_SAMPLE_LINEAR, 8);
    dst[begin + 7] = 3;
    pos = operation(dst, pos, FVM_PBJ_OP_ENDIF, 8);

    dst[pos++] = FVM_PBJ_OP_TEXTURE;
    dst[pos++] = 3;
    dst[pos++] = 4;
    pos = name(dst, pos, "image");

    dst[pos++] = FVM_PBJ_OP_META1;
    dst[pos++] = 0x10; /* EN: bool4, four 16-bit cells; RU: bool4, четыре 16-битные ячейки. */
    pos = name(dst, pos, "flags");
    memset(dst + pos, 0, 8);
    return pos + 8;
}


/* EN: Verify structure, ownership and transactional query errors for valid input.
 * RU: Проверить структуру, владение и транзакционные ошибки чтения корректного входа.
 */
static int valid(void)
{
    unsigned char data[256];
    FVM_Pbj *program;
    FVM_PbjRecord record;
    size_t size;
    size_t offset;
    size_t cursor;
    size_t i;
    int ok;

    size = fixture(data);
    program = NULL;
    offset = 12345;
    if (!check(fvm_pbj_open(data, size, &program, &offset) == FVM_OK &&
               program != NULL && offset == 12345, "open/copy")) {
        return 0;
    }
    ok = 1;
    memset(data, 0xff, size);
    cursor = 0;
    ok = check(fvm_pbj_record_count(program) == 14, "record count") && ok;
    for (i = 0; i < fvm_pbj_record_count(program); ++i) {
        if (!check(fvm_pbj_record(program, i, &record) == FVM_OK &&
                   record.offset == cursor && record.size > 0 &&
                   record.bytes[0] == record.opcode, "directory partition")) {
            ok = 0;
            break;
        }
        cursor += record.size;
        if (i == 0) {
            ok = check(record.opcode == FVM_PBJ_OP_NAME &&
                       record.name_size == 4 &&
                       memcmp(record.name, "demo", 4) == 0, "counted copied name") && ok;
        } else if (i == 2) {
            ok = check(record.owner_record == FVM_PBJ_NO_OWNER &&
                       record.name_size == 5, "global metadata") && ok;
        } else if (i == 4) {
            ok = check(record.owner_record == 3 && record.size == 73,
                       "matrix metadata/parameter owner") && ok;
        } else if (i == 7) {
            ok = check(record.opcode == FVM_PBJ_OP_SELECT &&
                       record.size == 16, "SELECT width") && ok;
        } else if (i == 13) {
            ok = check(record.owner_record == 12 && record.size == 16,
                       "bool metadata/texture owner") && ok;
        }
    }
    ok = check(cursor == size, "entire stream consumed") && ok;
    record.offset = 54321;
    ok = check(fvm_pbj_record(program, 14, &record) == FVM_NOT_FOUND &&
               record.offset == 54321, "query output unchanged") && ok;
    fvm_pbj_close(program);
    fvm_pbj_close(NULL);
    return ok;
}


/* EN: Check malformed input returns expected status and offset without
 * replacing the existing out handle (which is kept NULL).
 * RU: Проверить статус и смещение ошибки без замены out (остаётся NULL).
 */
static int rejected(const unsigned char *data, size_t size, FVM_Result expected,
                    size_t error)
{
    FVM_Pbj *out;
    FVM_Result result;
    size_t offset;
    int ok;

    out = NULL;
    offset = (size_t)-1;
    result = fvm_pbj_open(data, size, &out, &offset);
    ok = check(result == expected && offset == error && out == NULL,
               "transactional rejection/status/offset");
    fvm_pbj_close(out);
    return ok;
}


/* EN: Exercise every known instruction width, and truncation of each command
 * that has no additional control/texture dependency.
 * RU: Проверить длины всех известных команд и обрыв каждой команды
 * без дополнительных зависимостей управления/текстуры.
 */
static int widths(void)
{
    unsigned char data[16];
    unsigned int op;
    size_t width;
    FVM_Pbj *program;
    FVM_PbjRecord record;
    int ok;

    ok = 1;
    for (op = FVM_PBJ_OP_ADD; op <= FVM_PBJ_OP_BOOL_ALL; ++op) {
        if (op == FVM_PBJ_OP_SAMPLE_NEAREST || op == FVM_PBJ_OP_SAMPLE_LINEAR ||
            (op >= FVM_PBJ_OP_IF && op <= FVM_PBJ_OP_ENDIF)) {
            continue;
        }
        width = op == FVM_PBJ_OP_SELECT ? 16 : 8;
        operation(data, 0, op, width);
        program = NULL;
        if (!check(fvm_pbj_open(data, width, &program, NULL) == FVM_OK,
                   "valid instruction length")) {
            return 0;
        }
        ok = check(fvm_pbj_record(program, 0, &record) == FVM_OK &&
                   record.size == width, "exact instruction width") && ok;
        fvm_pbj_close(program);
        ok = rejected(data, width - 1, FVM_INVALID_ARGUMENT, 0) && ok;
    }
    return ok;
}


/* EN: Check malformed record fields, missing texture, unknown NOP/opcode/type,
 * duplicate ELSE, unmatched blocks, and byte/depth limits.
 * RU: Проверить неверные поля, отсутствие текстуры, неизвестные NOP/код/тип,
 * двойной ELSE, незакрытые блоки и ограничения байтов/глубины.
 */
static int malformed(void)
{
    unsigned char data[8 * (FVM_PBJ_MAX_NESTING + 1)];
    size_t i;
    int ok;

    data[0] = FVM_PBJ_OP_NOP;
    ok = rejected(data, 1, FVM_UNSUPPORTED, 0);
    data[0] = 0xff;
    ok = rejected(data, 1, FVM_UNSUPPORTED, 0) && ok;
    data[0] = FVM_PBJ_OP_META1;
    data[1] = 0xff;
    ok = rejected(data, 2, FVM_UNSUPPORTED, 0) && ok;
    data[1] = 0x0c;
    data[2] = 'x';
    ok = rejected(data, 3, FVM_INVALID_ARGUMENT, 0) && ok;
    data[3] = 0;
    ok = rejected(data, 4, FVM_INVALID_ARGUMENT, 0) && ok;
    data[0] = FVM_PBJ_OP_NAME;
    data[1] = 2;
    data[2] = 0;
    data[3] = 'x';
    ok = rejected(data, 4, FVM_INVALID_ARGUMENT, 0) && ok;
    operation(data, 0, FVM_PBJ_OP_SAMPLE_NEAREST, 8);
    ok = rejected(data, 8, FVM_INVALID_ARGUMENT, 0) && ok;
    operation(data, 0, FVM_PBJ_OP_IF, 8);
    ok = rejected(data, 8, FVM_INVALID_ARGUMENT, 8) && ok;
    operation(data, 8, FVM_PBJ_OP_ELSE, 8);
    operation(data, 16, FVM_PBJ_OP_ELSE, 8);
    ok = rejected(data, 24, FVM_INVALID_ARGUMENT, 16) && ok;
    operation(data, 0, FVM_PBJ_OP_ENDIF, 8);
    ok = rejected(data, 8, FVM_INVALID_ARGUMENT, 0) && ok;
    for (i = 0; i <= FVM_PBJ_MAX_NESTING; ++i) {
        operation(data, i * 8, FVM_PBJ_OP_IF, 8);
    }
    ok = rejected(data, sizeof(data), FVM_INVALID_ARGUMENT,
                  8 * FVM_PBJ_MAX_NESTING) && ok;
    ok = rejected(data, FVM_PBJ_MAX_BYTES + 1, FVM_INVALID_ARGUMENT, 0) && ok;
    return ok;
}


/* EN: A series of structurally known VERSION records tests the exact record
 * count limit. There is intentionally no execution or valid shader claim.
 * RU: Серия структурно известных записей VERSION проверяет предел количества.
 * Намеренно не является исполняемым или полноценным шейдером.
 */
static int record_limit(void)
{
    unsigned char *data;
    FVM_Pbj *program;
    size_t size;
    size_t i;
    int ok;

    size = (size_t)FVM_PBJ_MAX_RECORDS * 5;
    data = (unsigned char *)malloc(size + 5);
    if (!check(data != NULL, "allocate record limit fixture")) {
        return 0;
    }
    for (i = 0; i < size + 5; i += 5) {
        operation(data, i, FVM_PBJ_OP_VERSION, 5);
    }
    program = NULL;
    ok = check(fvm_pbj_open(data, size, &program, NULL) == FVM_OK,
               "exact record limit");
    ok = check(fvm_pbj_record_count(program) == FVM_PBJ_MAX_RECORDS,
               "record limit count") && ok;
    fvm_pbj_close(program);
    ok = rejected(data, size + 5, FVM_INVALID_ARGUMENT, size) && ok;
    free(data);
    return ok;
}


/* EN: Probe each interior truncation of a valid stream (no complete final
 * record) and a name beyond policy. Other complete prefixes may be valid
 * structural streams; no claim of executable shader completeness.
 * RU: Проверить каждый обрыв внутри записи корректного потока и имя сверх
 * предела. Полные префиксы могут быть структурно корректны; это не шейдер.
 */
static int record_truncation(void)
{
    unsigned char data[256];
    unsigned char *large;
    FVM_Pbj *program;
    FVM_Pbj *partial;
    FVM_PbjRecord record;
    size_t i;
    size_t n;
    size_t size;
    size_t error;
    FVM_PbjOpenIssue issue;
    int ok;

    size = fixture(data);
    program = NULL;
    if (!check(fvm_pbj_open(data, size, &program, NULL) == FVM_OK,
               "open truncation fixture")) {
        return 0;
    }
    ok = 1;
    for (i = 0; i < fvm_pbj_record_count(program); ++i) {
        if (fvm_pbj_record(program, i, &record) != FVM_OK) {
            ok = 0;
            break;
        }
        for (n = 1; n < record.size; ++n) {
            partial = NULL;
            error = (size_t)-1;
            ok = check(fvm_pbj_open(data, record.offset + n, &partial,
                                   &error) == FVM_INVALID_ARGUMENT &&
                       partial == NULL && error == record.offset,
                       "truncation inside record") && ok;
            fvm_pbj_close(partial);
            partial = NULL;
            error = (size_t)-1;
            issue = FVM_PBJ_OPEN_OTHER;
            ok = check(fvm_pbj_open_diagnostic(data, record.offset + n, &partial,
                    &error, &issue) == FVM_INVALID_ARGUMENT &&
                    partial == NULL && error == record.offset &&
                    issue == FVM_PBJ_OPEN_TRUNCATED, "EOF inside record") && ok;
            fvm_pbj_close(partial);
        }
    }
    fvm_pbj_close(program);
    large = (unsigned char *)malloc(FVM_PBJ_MAX_NAME_BYTES + 5);
    if (!check(large != NULL, "allocate name limit fixture")) {
        return 0;
    }
    large[0] = FVM_PBJ_OP_NAME;
    n = FVM_PBJ_MAX_NAME_BYTES + 1;
    large[1] = (unsigned char)(n & 255);
    large[2] = (unsigned char)(n >> 8);
    memset(large + 3, 'a', n);
    ok = rejected(large, n + 3, FVM_INVALID_ARGUMENT, 0) && ok;
    free(large);
    return ok;
}


/* EN: Distinguish missing record bytes from invalid/unsupported input without
 * changing the old API's result, offset or handle ownership. The issue
 * remains untouched on structural success.
 * RU: Отличить недостающие байты от неверного/неподдерживаемого входа,
 * сохраняя прежний код, смещение и владение. При успехе issue не меняется. */
static int diagnostic(void)
{
    unsigned char data[8] = {FVM_PBJ_OP_VERSION, 1, 0, 0, 0, 0, 0, 0};
    FVM_Pbj *program = NULL;
    FVM_PbjOpenIssue issue = FVM_PBJ_OPEN_TRUNCATED;
    size_t offset = (size_t)-1;
    int ok;

    ok = check(fvm_pbj_open_diagnostic(data, 5, &program, &offset, &issue) == FVM_OK &&
        program != NULL && issue == FVM_PBJ_OPEN_TRUNCATED && offset == (size_t)-1,
        "success preserves diagnostics");
    fvm_pbj_close(program);
    program = NULL;
    ok = check(fvm_pbj_open_diagnostic(data, 0, &program, &offset, &issue) == FVM_INVALID_ARGUMENT &&
        program == NULL && issue == FVM_PBJ_OPEN_OTHER && offset == 0, "empty input") && ok;
    data[0] = FVM_PBJ_OP_NOP;
    ok = check(fvm_pbj_open_diagnostic(data, 1, &program, &offset, &issue) == FVM_UNSUPPORTED &&
        program == NULL && issue == FVM_PBJ_OPEN_TRUNCATED && offset == 0, "one-byte NOP EOF") && ok;
    ok = check(fvm_pbj_open_diagnostic(data, 8, &program, &offset, &issue) == FVM_UNSUPPORTED &&
        program == NULL && issue == FVM_PBJ_OPEN_OTHER && offset == 0, "unknown NOP width") && ok;
    data[0] = 0xff;
    ok = check(fvm_pbj_open_diagnostic(data, 1, &program, &offset, &issue) == FVM_UNSUPPORTED &&
        program == NULL && issue == FVM_PBJ_OPEN_OTHER, "unknown opcode") && ok;
    operation(data, 0, FVM_PBJ_OP_IF, 8);
    ok = check(fvm_pbj_open_diagnostic(data, 8, &program, &offset, &issue) == FVM_INVALID_ARGUMENT &&
        program == NULL && issue == FVM_PBJ_OPEN_OTHER && offset == 8, "unclosed block") && ok;
    operation(data, 0, FVM_PBJ_OP_PARAMETER, 8);
    data[2] = 1;
    data[5] = 8;
    ok = check(fvm_pbj_open_diagnostic(data, 8, &program, &offset, &issue) == FVM_INVALID_ARGUMENT &&
        program == NULL && issue == FVM_PBJ_OPEN_OTHER, "invalid qualifier") && ok;
    return ok;
}


/* EN: Run independent native probes; zero on success, one on failure.
 * RU: Запустить независимые нативные проверки; ноль при успехе, один при ошибке.
 */
int main(void)
{
    int ok;

    ok = valid();
    ok = widths() && ok;
    ok = malformed() && ok;
    ok = record_limit() && ok;
    ok = record_truncation() && ok;
    ok = diagnostic() && ok;
    if (!ok) {
        return 1;
    }
    puts("PBJ record framing, ownership, conditional, EOF and resource limits passed");
    return 0;
}
