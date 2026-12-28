/* Copyright (c) 2026 bhgv
 * EN: Copy ByteArray wire storage through a FlashVM object graph.
 * RU: Копировать хранилище ByteArray через граф объектов FlashVM.
 */
#ifndef FVM_AVM2_BYTE_ARRAY_SNAPSHOT_HPP
#define FVM_AVM2_BYTE_ARRAY_SNAPSHOT_HPP /* Guard the native ByteArray graph codec. */
#include "../details/string.hpp"
#include "flashvm/value.h"

namespace fvm_avm2
{


/* EN: Return the stored payload size including cursor, endian and encoding.
 * RU: Вернуть длину полезной нагрузки с позицией, порядком байтов и кодировкой. */
size_t byte_array_snapshot_size(const FVM_Object &object);


/* EN: Write a detached copy of the rooted ByteArray object into output.
 * RU: Записать независимую копию удерживаемого объекта ByteArray в output. */
FVM_Result byte_array_snapshot(const FVM_Object &object, size_t limit, fvm_detail::string &output);


/* EN: Validate the counted state without allocating or inspecting text encoding.
 * RU: Проверить состояние заданной длины без выделений и проверки кодировки текста. */
bool byte_array_snapshot_valid(const fvm_detail::string &input);


/* [GC:] EN: Allocate one receiving ByteArray under the native graph's rollback scope.
 * RU: Создать принимающий ByteArray в области отката нативного графа. */
FVM_Result restore_byte_array(FVM_Context *context, const fvm_detail::string &input, FVM_Object *&object);
}
#endif
