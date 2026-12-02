/* Copyright (c) 2026 bhgv
 * EN: Copy counted binary SWF blocks through managed graph strings.
 * RU: Копирование двоичных блоков SWF через строки управляемого графа.
 */
#ifndef FVM_SWF_RETAINED_BYTES_HPP
#define FVM_SWF_RETAINED_BYTES_HPP /* Guard managed binary storage. */
#include "flashvm/value.h"
#include "../details/vector.hpp"

namespace fvm_swf
{


/* [GC:] EN: Copy a binary block to an index in the owning context.
 * RU: Скопировать двоичный блок по индексу в контекст владельца. */
FVM_Result store_block(FVM_Context *context, FVM_Object *blocks, unsigned long index, const unsigned char *bytes,
    size_t size);


/* [GC:] EN: Decode a retained block while the VM owner protects its string.
 * RU: Прочитать сохранённый блок, пока поток VM удерживает строку. */
FVM_Result load_block(const FVM_Value &value, size_t limit, fvm_detail::vector<unsigned char> &out);
}
#endif
