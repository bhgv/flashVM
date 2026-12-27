/* Copyright (c) 2026 bhgv
 * EN: Inspect a source-built float parameter and its default metadata.
 * RU: Просмотреть сформированный из исходников float-параметр и его метаданные.
 */

#include <stdio.h>            /* EN: Print result; RU: вывести результат. */
#include <string.h>           /* EN: Write names; RU: записать имена. */
#include "flashvm/pbj_info.h" /* EN: Typed native C ABI; RU: типизированный C ABI. */


/* EN: Append a scalar output declaration at pos, caller ensures capacity.
 * RU: Добавить скалярный выход с pos, ёмкость обеспечивает вызывающий.
 */
static size_t output(unsigned char *data, size_t pos, unsigned int reg, const char *name)
{
    size_t n = strlen(name) + 1;    /* EN: Include terminator; RU: учесть терминатор. */
    data[pos++] = FVM_PBJ_OP_PARAMETER; /* EN: Register record; RU: запись регистра. */
    data[pos++] = FVM_PBJ_PARAMETER_OUTPUT; /* EN: Only exact qualifier 2 is output; RU: лишь 2 — выход. */
    data[pos++] = FVM_PBJ_TYPE_FLOAT; /* EN: Scalar output; RU: скалярный выход. */
    data[pos++] = (unsigned char)reg; /* EN: LE16 low byte; RU: младший байт LE16. */
    data[pos++] = 0;               /* EN: Float bank; RU: float-банк. */
    data[pos++] = 8;               /* EN: R lane; RU: канал R. */
    memcpy(data + pos, name, n);   /* EN: Copy counted name with NUL; RU: скопировать имя с NUL. */
    return pos + n;                /* EN: Next record position; RU: позиция следующей записи. */
}


/* EN: Build, inspect and release typed records; zero means correct metadata.
 * RU: Построить, просмотреть и освободить типизированные записи; ноль при корректных метаданных.
 */
int main(void)
{
    unsigned char data[64];      /* EN: Temporary source-built bytes; RU: временные байты из исходников. */
    size_t pos;                  /* EN: Next byte position; RU: позиция следующего байта. */
    FVM_Pbj *program;            /* EN: Owned record directory; RU: каталог во владении. */
    FVM_PbjParameterInfo param;  /* EN: Borrowed declaration view; RU: заимствованное объявление. */
    FVM_PbjMetadataInfo meta;    /* EN: Borrowed key, copied number; RU: заимствованный ключ, копия числа. */
    double value;                /* EN: Decoded finite number; RU: декодированное конечное число. */

    pos = 0;                    /* EN: Start stream; RU: начало потока. */
    data[pos++] = FVM_PBJ_OP_PARAMETER; /* EN: Register declaration; RU: объявление регистра. */
    data[pos++] = FVM_PBJ_PARAMETER_INPUT; /* EN: Input qualifier; RU: квалификатор входа. */
    data[pos++] = FVM_PBJ_TYPE_FLOAT; /* EN: Scalar float; RU: скаляр float. */
    data[pos++] = 1;            /* EN: Register index LE16 low; RU: младший байт индекса LE16. */
    data[pos++] = 0;            /* EN: High byte and float bank; RU: старший байт и float-банк. */
    data[pos++] = 8;            /* EN: R lane; RU: канал R. */
    memcpy(data + pos, "gain", 5); /* EN: Name including NUL; RU: имя с NUL. */
    pos += 5;                   /* EN: Finish declaration; RU: завершить объявление. */
    data[pos++] = FVM_PBJ_OP_META2; /* EN: Parameter metadata; RU: метаданные параметра. */
    data[pos++] = FVM_PBJ_TYPE_FLOAT; /* EN: Typed default; RU: типизированное значение. */
    memcpy(data + pos, "defaultValue", 13); /* EN: Metadata key and NUL; RU: ключ и NUL. */
    pos += 13;                  /* EN: Advance beyond key; RU: пройти ключ. */
    data[pos++] = 0x40;         /* EN: Binary32 2.0 BE high byte; RU: старший байт binary32 2.0 BE. */
    memset(data + pos, 0, 3);  /* EN: Remaining constant bytes; RU: остальные байты константы. */
    pos += 3;                  /* EN: Complete metadata; RU: завершить метаданные. */
    pos = output(data, pos, 9, "first"); /* EN: Earlier output, higher register; RU: прежний выход, старший регистр. */
    pos = output(data, pos, 3, "last");  /* EN: Last output in declaration order; RU: последний объявленный выход. */

    program = NULL;            /* EN: No owner yet; RU: ещё нет владельца. */
    if (fvm_pbj_open(data, pos, &program, NULL) != FVM_OK) { /* EN: Frame the byte stream; RU: разобрать поток. */
        return 1;              /* EN: No handle to close; RU: закрывать нечего. */
    }                          /* EN: Immutable owned copy; RU: неизменяемая собственная копия. */
    if (fvm_pbj_parameter_info(program, 0, &param) != FVM_OK || /* EN: Query register; RU: запрос регистра. */
        fvm_pbj_metadata_info(program, 1, &meta) != FVM_OK || /* EN: Query metadata; RU: запрос метаданных. */
        meta.owner_record != 0 || meta.type != FVM_PBJ_TYPE_FLOAT || meta.cell_count != 1 || /* EN: Check association/type; RU: проверить связь/тип. */
        fvm_pbj_binary32_number(meta.value.float_bits[0], &value) != FVM_OK) { /* EN: Convert exact bits; RU: преобразовать биты. */
        fvm_pbj_close(program); /* EN: Release on failure; RU: освободить при ошибке. */
        return 1;              /* EN: Report failed query; RU: сообщить ошибку. */
    }                          /* EN: Borrowed name remains valid; RU: имя пока действительно. */
    printf("PBJ %.*s:%s default=%.1f\n", /* EN: Counted name and typed value; RU: имя с длиной и значение. */
           (int)param.name_size, (const char *)param.name, fvm_pbj_type_name(param.type), value); /* EN: Do not assume NUL; RU: не предполагать NUL. */
    if (fvm_pbj_last_output(program, &param) != FVM_OK || param.register_index != 3) { /* EN: Last, not highest; RU: последний, не максимальный. */
        fvm_pbj_close(program);  /* EN: Release on error; RU: освободить при ошибке. */
        return 1;               /* EN: No valid output descriptor; RU: нет верного описания. */
    }                           /* EN: Name borrows live program; RU: имя заимствовано у живой программы. */
    printf("PBJ last output: %.*s (r%u)\n", (int)param.name_size, (const char *)param.name, param.register_index); /* EN: Read borrowed name; RU: прочитать заимствованное имя. */
    fvm_pbj_close(program);     /* EN: Invalidate borrowed views; RU: завершить жизнь представлений. */
    return value == 2.0 ? 0 : 1; /* EN: Numeric copy still valid; RU: числовая копия действительна. */
}                               /* EN: End tutorial; RU: конец примера. */
