/* Copyright (c) 2026 bhgv
 * EN: Connect typed FileReference transfers to the owner file service.
 * RU: Подключить передачи FileReference AS3 к файловой службе владельца.
 */
#ifndef FVM_AVM2_LIBRARY_FILES_HPP
#define FVM_AVM2_LIBRARY_FILES_HPP
#include "names.hpp"

namespace fvm_avm2
{

/* [GC:] EN: Queue a transfer using the caller's rooted URLRequest and optional name.
 * RU: Поставить передачу в очередь с удерживаемыми URLRequest и необязательным именем. */
FVM_Result file_transfer(FVM_Object &target, bool upload, size_t count, const FVM_Value *args, FVM_Value &out);


/* EN: Identify the SWF 10-only names in a counted AS3 value.
 * RU: Определить имена, доступных с SWF 10, в строке AS3 известной длины. */
bool file_load_member(const FVM_Value &name);


/* EN: Match the new members in the calling profile, not the Stage's profile.
 * RU: Допускать новые члены по профилю вызывающего, а не по профилю Stage. */
bool file_load_supported(FVM_Context *context);


/* [GC:] EN: Start a local read of the owner's opaque approved selection.
 * RU: Начать локальное чтение непрозрачного разрешённого выбора владельца. */
FVM_Result file_load(FVM_Object &target, FVM_Value &out);


/* [GC:] EN: Queue a bounded data snapshot from rooted arguments for explicit host consent.
 * RU: Поставить ограниченный снимок удерживаемых данных в очередь для согласия хоста. */
FVM_Result file_save(FVM_Object &target, size_t count, const FVM_Value *args, FVM_Value &out);


/* EN: Read a checked native metadata key from the target in its owner context.
 * out borrows the managed value; return NOT_FOUND for an invalid receiver.
 * RU: Читать проверенный ключ метаданных цели в контексте владельца.
 * out заимствует управляемое значение; неверный получатель даёт NOT_FOUND. */
FVM_Result file_metadata(FVM_Object &target, const char *key, FVM_Value &out);


/* [GC:] EN: Get the successful load's retained ByteArray or a sequence error.
 * RU: Получить удерживаемый ByteArray успешной загрузки или ошибку порядка. */
FVM_Result file_data(FVM_Object &target, FVM_Value &out);


/* [GC:] EN: Translate a file owner notification into a typed AS3 event.
 * RU: Преобразовать уведомление файловой службы в типизированное событие AS3. */
FVM_Result file_event(FVM_Object &target, const char *event, double a, double b);
}
#endif
