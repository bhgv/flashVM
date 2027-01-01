/* Copyright (c) 2027 bhgv
 * EN: Compare live native rasters for AS3 and the owner-local FRE adapter.
 * RU: Сравнить живые растры для AS3 и адаптера FRE в контексте владельца.
 */
#ifndef FVM_AVM2_BITMAP_DIFFERENCE_HPP
#define FVM_AVM2_BITMAP_DIFFERENCE_HPP
#include "../standard/bitmap_state.hpp"
class FVM_ExecutionWorkScope;

namespace fvm_avm2
{


/* [GC:] EN: Borrow two rooted, complete buffers. Pass an empty output vector.
 * On success use the numeric code if the vector stayed empty. Limit the
 * difference allocation in bytes and charge one work step per 4096 bytes.
 * RU: Заимствовать два полных удерживаемых буфера. Передать пустой вектор.
 * При успешном вызове без новых пикселей использовать числовой код. Ограничить
 * выделение в байтах и учесть один шаг работы на каждые 4096 байт. */
FVM_Result bitmap_difference(FVM_ExecutionWorkScope &work, const FVM_BitmapState &a,
    const FVM_BitmapState &b, size_t limit, int &code, fvm_detail::vector<unsigned char> &pixels);
}
#endif
