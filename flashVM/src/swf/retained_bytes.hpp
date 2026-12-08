/* Copyright (c) 2026 bhgv
 * EN: Copy counted binary SWF blocks through managed graph strings.
 * RU: Копирование двоичных блоков SWF через строки управляемого графа.
 */
#ifndef FVM_SWF_RETAINED_BYTES_HPP
#define FVM_SWF_RETAINED_BYTES_HPP /* Guard managed binary storage. */
#include "flashvm/value.h"
#include "../core/debug_origin.h"
#include "../details/vector.hpp"

namespace fvm_swf
{


/* [GC:] EN: Copy size bytes into blocks at index. Optionally associate the
 * stored string with a canonical action range on the context's owner thread.
 * RU: Скопировать size байтов в blocks по index. В потоке владельца можно
 * связать сохранённую строку с каноническим диапазоном действий. */
FVM_Result store_block(FVM_Context *context, FVM_Object *blocks, unsigned long index, const unsigned char *bytes,
    size_t size, const FVM_DebugOrigin *origin = 0);


/* [GC:] EN: Decode a retained block while the VM owner protects its string.
 * RU: Прочитать сохранённый блок, пока поток VM удерживает строку. */
FVM_Result load_block(const FVM_Value &value, size_t limit, fvm_detail::vector<unsigned char> &out);
}
#endif
