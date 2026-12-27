/* Copyright (c) 2026 bhgv
 * EN: Inspect a source-built PBJ header without interpreting shader instructions.
 * RU: Просмотреть заголовок PBJ, сформированный исходным кодом, без исполнения шейдера.
 */

#include <stdio.h>       /* EN: Print results; RU: вывод результатов. */
#include <string.h>      /* EN: Copy counted name; RU: копирование имени с длиной. */
#include "flashvm/pbj.h" /* EN: Public C ABI; RU: публичный C ABI. */


/* EN: Build and query two PBJ records; return zero when the directory is correct.
 * RU: Построить и прочитать две записи PBJ; ноль при корректном каталоге.
 */
int main(void)
{
    unsigned char input[32]; /* EN: Temporary input; RU: временный вход. */
    size_t pos;              /* EN: Bytes written; RU: записанные байты. */
    size_t error;            /* EN: Failure offset; RU: смещение ошибки. */
    FVM_Pbj *program;        /* EN: Owned result; RU: результат во владении. */
    FVM_PbjOpenIssue issue;  /* EN: Rejection reason; RU: причина отказа. */
    FVM_PbjRecord view;      /* EN: Borrowed record; RU: заимствованная запись. */

    pos = 0;                         /* EN: Start stream; RU: начало потока. */
    input[pos++] = FVM_PBJ_OP_NAME;    /* EN: Counted name record; RU: запись имени. */
    input[pos++] = 4;                 /* EN: LE16 length, low byte; RU: младший байт длины LE16. */
    input[pos++] = 0;                 /* EN: High byte; RU: старший байт. */
    memcpy(input + pos, "demo", 4);   /* EN: Counted bytes, no NUL; RU: байты без NUL. */
    pos += 4;                         /* EN: Advance past name; RU: пройти имя. */
    input[pos++] = FVM_PBJ_OP_VERSION; /* EN: Version record; RU: запись версии. */
    input[pos++] = 1;                 /* EN: LE32 version low byte; RU: младший байт версии LE32. */
    memset(input + pos, 0, 3);        /* EN: Three remaining bytes; RU: три оставшихся байта. */
    pos += 3;                         /* EN: Complete the record; RU: завершить запись. */

    program = NULL;                  /* EN: No previous owner; RU: нет прежнего владельца. */
    error = 0;                       /* EN: Default diagnostic; RU: начальная диагностика. */
    if (fvm_pbj_open(input, pos, &program, &error) != FVM_OK) { /* EN: Decode safely; RU: безопасный разбор. */
        fprintf(stderr, "PBJ error at byte %lu\n", (unsigned long)error); /* EN: Report offset; RU: сообщить смещение. */
        return 1;                    /* EN: No handle to close; RU: освобождать нечего. */
    }                                /* EN: Program now owns its copy; RU: программа владеет копией. */
    if (fvm_pbj_record_count(program) != 2 || /* EN: Check complete count; RU: проверить количество. */
        fvm_pbj_record(program, 0, &view) != FVM_OK || view.name_size != 4) { /* EN: Borrow first view; RU: заимствовать запись. */
        fvm_pbj_close(program);      /* EN: Release on query failure; RU: освободить при ошибке. */
        return 1;                   /* EN: Report test failure; RU: код ошибки. */
    }                               /* EN: View is valid while program lives; RU: данные живы до закрытия. */
    printf("PBJ: %lu records, first name %.*s\n", /* EN: Counted print; RU: вывод с длиной. */
           (unsigned long)fvm_pbj_record_count(program), (int)view.name_size, (const char *)view.name); /* EN: Never require NUL; RU: NUL не требуется. */
    fvm_pbj_close(program);          /* EN: Invalidate all borrowed views; RU: завершить жизнь представлений. */
    /* EN: Remove the final version byte: no new handle, precise diagnostic.
     * RU: Удалить последний байт версии: без нового объекта, точный отказ. */
    program = NULL;
    issue = FVM_PBJ_OPEN_OTHER;
    if (fvm_pbj_open_diagnostic(input, pos - 1, &program, &error, &issue) !=
            FVM_INVALID_ARGUMENT || program != NULL ||
            issue != FVM_PBJ_OPEN_TRUNCATED) {
        fvm_pbj_close(program);
        return 1;
    }
    printf("PBJ: truncated record at byte %lu\n", (unsigned long)error);
    return 0;                       /* EN: Success; RU: успех. */
}                                   /* EN: End tutorial; RU: конец примера. */
