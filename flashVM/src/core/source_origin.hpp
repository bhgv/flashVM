/* Copyright (c) 2026 bhgv
 * EN: Connect canonical SWF byte ranges to native source debugger identities.
 * RU: Связать диапазоны канонического SWF с идентификаторами отладчика.
 */
#ifndef FVM_SOURCE_ORIGIN_HPP
#define FVM_SOURCE_ORIGIN_HPP
#include "debug_origin.h"
#include "../details/vector.hpp"
#include "flashvm/value.h"


/* EN: Reset the loaded image identity after replacing the context's SWF bytes.
 * Reuse the installed symbols' identity only when all canonical bytes match.
 * RU: При замене SWF контекста сбросить его идентификатор. Использовать
 * идентификатор загруженных символов только при полном совпадении байтов. */
void fvm_debug_movie_replaced(FVM_Context *context);


/* EN: Identify validated canonical bytes from the loaded movie or an import
 * matching installed symbols. Return zero for an unmatched separate import.
 * RU: Определить образ проверенных байтов загруженного SWF или импорта
 * с подходящими символами. Для отдельного импорта без карты вернуть ноль. */
unsigned long fvm_debug_movie_image(FVM_Context *context, const fvm_detail::vector<unsigned char> &bytes);


/* [GC:] EN: Read the origin of a retained action string on the owner thread.
 * A fresh, ordinary or deserialized string has an empty origin.
 * RU: Прочитать позицию сохранённой строки байткода в потоке владельца.
 * У новой, обычной или восстановленной из графа строки привязка пуста. */
FVM_DebugOrigin fvm_debug_block_origin(const FVM_Context *context, const FVM_Value &code);

#endif
