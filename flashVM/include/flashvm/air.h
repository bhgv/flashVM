/* Copyright (c) 2026 bhgv
 * EN: Explicit admission of a standalone AIR root using the shared AVM2 subset.
 * RU: Явный допуск корневого фильма AIR на общем подмножестве AVM2.
 */
#ifndef FLASHVM_AIR_H
#define FLASHVM_AIR_H /* Public C89 guard / Защита интерфейса C89. */
#include "swf.h"

#ifdef __cplusplus
extern "C" {
#endif

/* EN: These selectors identify a runtime family, independent of Player ceilings,
 * descriptor version, OS privileges and the accepted ABC format.
 * RU: Селекторы задают семейство среды отдельно от предела Player,
 * версии дескриптора, прав ОС и допустимого формата ABC. */
typedef enum FVM_AIRProfile
{
    FVM_AIR_33_1 = 331, /* AIR 33.1, SWF44. */
    FVM_AIR_50 = 500,   /* AIR 50.x, SWF50. */
    FVM_AIR_51 = 510    /* AIR 51.x, SWF51. */
} FVM_AIRProfile;


/* EN: Inspect one exact AIR FWS/CWS/ZWS container without executing it. Borrow data
 * for size bytes. Set info->struct_size first. A nonzero limit up to the default
 * bounds encoded bytes, decoded bytes and the existing parser budget. No output
 * changes on rejection. No AIR package, signed wrapper or descriptor processing.
 * RU: Проверить точный контейнер AIR FWS/CWS/ZWS без выполнения. Заимствовать
 * size байтов data. Заранее задать info->struct_size. Ненулевой limit до штатного
 * предела ограничивает ввод, распаковку и бюджет парсера. При отказе выход прежний.
 * Пакеты AIR, подписанные оболочки и дескрипторы не обрабатываются. */
FVM_API FVM_Result fvm_air_inspect(FVM_AIRProfile profile, const void *data, size_t size,
    size_t limit, FVM_SWFInfo *info);


/* [GC:] EN: Owner-thread equivalent of fvm_load_memory for a single explicit AIR
 * root. The host chooses profile and retains data only for this call. Accept
 * existing AVM2 instructions, tags and native services only. No privileges or
 * implicit AIR admission for children. Use the normal install and advance APIs.
 * RU: Аналог fvm_load_memory в потоке владельца для одного корня AIR. Хост
 * выбирает профиль и сохраняет data только до возврата. Допускаются существующие
 * инструкции AVM2, теги и службы. Дополнительных прав и автоматического допуска
 * AIR для дочерних фильмов нет. Установка и продвижение через обычный API. */
FVM_API FVM_Result fvm_air_load_memory(FVM_Context *context, FVM_AIRProfile profile,
    const void *data, size_t size);

#ifdef __cplusplus
}
#endif
#endif
