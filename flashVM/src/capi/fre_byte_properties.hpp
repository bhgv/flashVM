/* Copyright (c) 2026 bhgv
 * EN: Trusted native ByteArray property subset in an active FRE callback.
 * RU: Встроенные свойства ByteArray в текущем обработчике FRE.
 */
#ifndef FVM_FRE_BYTE_PROPERTIES_HPP
#define FVM_FRE_BYTE_PROPERTIES_HPP
#include "fre_frame.hpp"
#include "../avm2/byte_array.hpp"

class FVM_ExecutionWorkScope;

namespace fvm_fre
{


/* [GC:] EN: Allocate an empty local ByteArray with the current movie's
 * encoding. On success the caller must immediately root value.
 * RU: Создать пустой локальный ByteArray с кодированием текущего фильма.
 * При успехе вызывающий сразу закрепляет value. */
FVM_Result new_private_bytes(Frame &frame, FVM_ExecutionWorkScope &work, FVM_Value &value);


/* EN: Identify one supported property, without searching dynamic names.
 * RU: Определить поддерживаемое свойство без динамического поиска. */
FREResult byte_property(const fvm_avm2::ByteArray &bytes, const char *name, bool write);

/* [GC:] EN: Read a trusted property and store its primitive in this frame.
 * RU: Прочитать встроенное свойство и сохранить примитив в кадре. */
FREResult read_byte_property(Frame &frame, fvm_avm2::ByteArray &bytes, const char *name, FREObject *out);

/* EN: Assign an exact primitive, without guest coercion; charge native work
 * and growth before committing. RU: Записать точный примитив без преобразования
 * гостя; учесть работу и рост до изменения. */
FREResult write_byte_property(Frame &frame, fvm_avm2::ByteArray &bytes, const char *name, const FVM_Value &value);
}
#endif
