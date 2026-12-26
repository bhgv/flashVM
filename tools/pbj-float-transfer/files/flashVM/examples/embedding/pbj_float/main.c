/* Copyright (c) 2026 bhgv
 * EN: Compile and execute one source-built constant float PBJ sample.
 * RU: Скомпилировать и выполнить один постоянный float-отсчёт PBJ из исходников.
 */

#include <stdio.h>             /* EN: Print result; RU: вывести результат. */
#include <string.h>            /* EN: Write name/padding; RU: записать имя/заполнение. */
#include "flashvm/pbj_float.h" /* EN: Shared plan C ABI; RU: общий C ABI плана. */


/* EN: Construct, compile, execute and release a simple plan; zero on success.
 * RU: Построить, скомпилировать, выполнить и освободить простой план; ноль при успехе.
 */
int main(void)
{
    unsigned char data[64]; /* EN: Temporary wire bytes; RU: временные байты формата. */
    size_t pos;             /* EN: Written bytes; RU: записанные байты. */
    FVM_Pbj *source;        /* EN: Owned directory; RU: каталог во владении. */
    FVM_PbjFloatPlan *plan; /* EN: Owned IR plan; RU: IR-план во владении. */
    FVM_PbjFloatInfo info;  /* EN: Plan arity; RU: арность плана. */
    float output;           /* EN: One output lane; RU: один выходной канал. */

    pos = 0;                               /* EN: Start stream; RU: начало потока. */
    data[pos++] = FVM_PBJ_OP_VERSION;        /* EN: Version record; RU: запись версии. */
    data[pos++] = 1;                        /* EN: Version 1 LE32; RU: версия 1 LE32. */
    memset(data + pos, 0, 3);               /* EN: Remaining bytes; RU: оставшиеся байты. */
    pos += 3;                               /* EN: Advance cursor; RU: сдвинуть курсор. */
    data[pos++] = FVM_PBJ_OP_PARAMETER;      /* EN: Declare output; RU: объявить выход. */
    data[pos++] = 2;                        /* EN: Output qualifier; RU: квалификатор выхода. */
    data[pos++] = 1;                        /* EN: float scalar; RU: скаляр float. */
    data[pos++] = 0;                        /* EN: Register 0 LE16; RU: регистр 0 LE16. */
    data[pos++] = 0;                        /* EN: High byte; RU: старший байт. */
    data[pos++] = 8;                        /* EN: R lane; RU: канал R. */
    memcpy(data + pos, "out", 4);            /* EN: Parameter name plus NUL; RU: имя с NUL. */
    pos += 4;                               /* EN: Finish declaration; RU: завершить объявление. */
    data[pos++] = FVM_PBJ_OP_LOAD;           /* EN: Immediate load; RU: загрузка константы. */
    data[pos++] = 0;                        /* EN: Destination register low; RU: младший байт регистра. */
    data[pos++] = 0;                        /* EN: Destination register high; RU: старший байт. */
    data[pos++] = 8U << 4;                  /* EN: R write mask; RU: маска записи R. */
    data[pos++] = 0x40;                     /* EN: binary32 2.0 big-endian high byte; RU: старший байт binary32 2.0. */
    memset(data + pos, 0, 3);               /* EN: Remaining immediate bytes; RU: остаток константы. */
    pos += 3;                               /* EN: Complete instruction; RU: завершить команду. */

    source = NULL;                         /* EN: No owned handle yet; RU: дескриптора ещё нет. */
    plan = NULL;                           /* EN: No owned plan yet; RU: плана ещё нет. */
    if (fvm_pbj_open(data, pos, &source, NULL) != FVM_OK) { /* EN: Frame input; RU: разобрать структуру. */
        return 1;                          /* EN: No owner to free; RU: освобождать нечего. */
    }                                      /* EN: Directory owns its bytes; RU: каталог владеет байтами. */
    if (fvm_pbj_float_plan_create(source, &plan, &info) != FVM_OK) { /* EN: Validate/compile; RU: проверить/скомпилировать. */
        fvm_pbj_close(source);             /* EN: Release on failure; RU: освободить при ошибке. */
        return 1;                          /* EN: Compile error; RU: ошибка компиляции. */
    }                                      /* EN: Independent plan now exists; RU: план независим. */
    fvm_pbj_close(source);                 /* EN: Directory no longer needed; RU: каталог больше не нужен. */
    if (info.input_count != 0 || info.output_count != 1 || /* EN: Verify exact arity; RU: проверить арность. */
        fvm_pbj_float_plan_run(plan, NULL, 0, &output, 1) != FVM_OK) { /* EN: Execute one sample; RU: исполнить отсчёт. */
        fvm_pbj_float_plan_destroy(plan);  /* EN: Free plan on error; RU: освободить при ошибке. */
        return 1;                          /* EN: Report failed run; RU: сообщить ошибку. */
    }                                      /* EN: Output now valid; RU: результат теперь действителен. */
    printf("PBJ float output: %.1f\n", (double)output); /* EN: Print raw value, not pixel color; RU: сырое значение, не цвет. */
    fvm_pbj_float_plan_destroy(plan);      /* EN: Release plan; RU: освободить план. */
    return output == 2.0f ? 0 : 1;          /* EN: Exact expected result; RU: точное ожидаемое значение. */
}                                          /* EN: End tutorial; RU: конец примера. */
