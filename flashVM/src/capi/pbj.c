/* Copyright (c) 2026 bhgv
 * EN: Own the PBJ input copy and immutable bounded record directory.
 * RU: Владение копией входа PBJ и неизменяемым ограниченным каталогом.
 */

#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "pbj_private.h"


/* EN: Construct a transactional owned program from data/size; publish through
 * out only after two scans (count and fill). error_offset is optional.
 * RU: Создать объект владения из data/size; заполнить out только после двух
 * проходов (подсчёт и заполнение). error_offset необязателен.
 */
FVM_Result fvm_pbj_open_diagnostic_poll(const unsigned char *data, size_t size,
    FVM_Pbj **out, size_t *error_offset, FVM_PbjOpenIssue *issue, FVM_PbjPreparePoll poll, void *opaque)
{
    FVM_Pbj *program;
    FVM_Result result;
    size_t offset;
    size_t count;
    int refused = 0;
    FVM_PbjOpenIssue reason = FVM_PBJ_OPEN_OTHER;

    offset = 0;
    if (out == NULL || data == NULL || size == 0 || size > FVM_PBJ_MAX_BYTES) {
        if (error_offset != NULL) {
            *error_offset = offset;
        }
        if (issue != NULL) {
            *issue = reason;
        }
        return FVM_INVALID_ARGUMENT;
    }
    if (CHAR_BIT != 8) {
        return FVM_UNSUPPORTED;
    }

    program = (FVM_Pbj *)malloc(sizeof(*program));
    if (program == NULL) {
        return FVM_OUT_OF_MEMORY;
    }
    program->records = NULL;
    program->count = 0;
    program->data = (unsigned char *)malloc(size);
    if (program->data == NULL) {
        fvm_pbj_close(program);
        return FVM_OUT_OF_MEMORY;
    }
    memcpy(program->data, data, size);

    result = fvm_pbj_scan(program->data, size, NULL, 0, &count, &offset, &reason, poll, opaque, &refused, NULL);
    if (result == FVM_OK) {
        if (count > ((size_t)-1) / sizeof(*program->records)) {
            result = FVM_OUT_OF_MEMORY;
        } else {
            program->records = (FVM_PbjRecord *)malloc(count * sizeof(*program->records));
            if (program->records == NULL) {
                result = FVM_OUT_OF_MEMORY;
            } else {
                result = fvm_pbj_scan(program->data, size, program->records,
                                      count, &program->count, &offset, &reason, poll, opaque, &refused, &program->summary);
            }
        }
    }

    if (result != FVM_OK) {
        if (error_offset != NULL && !refused && result != FVM_OUT_OF_MEMORY) {
            *error_offset = offset;
        }
        if (issue != NULL && !refused && result != FVM_OUT_OF_MEMORY) {
            *issue = reason;
        }
        fvm_pbj_close(program);
        return result;
    }
    *out = program;
    return FVM_OK;
}


/* EN: Preserve the diagnostic entry without a callback.
 * RU: Сохранить диагностический вход без callback. */
FVM_Result fvm_pbj_open_diagnostic(const unsigned char *data, size_t size,
    FVM_Pbj **out, size_t *error_offset, FVM_PbjOpenIssue *issue)
{
    return fvm_pbj_open_diagnostic_poll(data, size, out, error_offset, issue, NULL, NULL);
}


/* EN: Legacy entry reuses the same scan and preserves its result contract.
 * RU: Прежний вход использует тот же разбор и сохраняет контракт результата. */
FVM_Result fvm_pbj_open(const unsigned char *data, size_t size,
                       FVM_Pbj **out, size_t *error_offset)
{
    return fvm_pbj_open_diagnostic(data, size, out, error_offset, NULL);
}


/* EN: Release program's owned directory and copy; NULL is harmless.
 * RU: Освободить каталог и копию program; NULL безвреден.
 */
void fvm_pbj_close(FVM_Pbj *program)
{
    if (program != NULL) {
        free(program->records);
        free(program->data);
        free(program);
    }
}


/* EN: Number of records in live program, or zero for NULL.
 * RU: Число записей живой program или ноль для NULL.
 */
size_t fvm_pbj_record_count(const FVM_Pbj *program)
{
    if (program == NULL) {
        return 0;
    }
    return program->count;
}


/* EN: Read a borrowed view for index into out without allocation or mutation.
 * RU: Прочитать заимствованное представление index в out без выделения и изменений.
 */
FVM_Result fvm_pbj_record(const FVM_Pbj *program, size_t index,
                         FVM_PbjRecord *out)
{
    if (program == NULL || out == NULL) {
        return FVM_INVALID_ARGUMENT;
    }
    if (index >= program->count) {
        return FVM_NOT_FOUND;
    }
    *out = program->records[index];
    return FVM_OK;
}
