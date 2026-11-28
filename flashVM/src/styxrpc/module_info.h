/* Copyright (c) 2026 bhgv
 * EN: Materialize owner-local declarations from copied Dis metadata.
 * RU: Создание локальных деклараций из скопированных метаданных Dis.
 */
#ifndef FVM_STYXRPC_MODULE_INFO_H
#define FVM_STYXRPC_MODULE_INFO_H
#include "flashvm/styxrpc_module.h"


/* [GC:] EN: Consume the native bytes and create a rooted information object.
 * RU: Принять байты и создать объект описания под корнем. */
FVM_Result fvm_styxrpc_info_object(FVM_Context *context, StyxRpcDisBytes bytes, FVM_Value *out);


/* [GC:] EN: Borrow the checked bytes and parsed views while value remains rooted.
 * RU: Заимствовать проверенные байты и области, пока value удерживается корнем. */
StyxRpcDisBytes fvm_styxrpc_info_bytes(FVM_Context *context, const FVM_Value *value,
    StyxRpcDisInfo *parsed);


/* EN: Convert a metadata read failure into the script-facing diagnostic.
 * RU: Преобразовать отказ чтения метаданных в диагностику скрипта. */
FVM_Result fvm_styxrpc_info_error(FVM_Context *context, StyxRpcStatus status);


/* EN: Read metadata on an OS file handle without changing its logical offset.
 * RU: Прочитать метаданные открытого файла без изменения его логического смещения. */
FVM_Result fvm_os_file_module_info(FVM_Context *, FVM_Object *, unsigned,
    const FVM_Value *, FVM_Value *, void *);
#endif
