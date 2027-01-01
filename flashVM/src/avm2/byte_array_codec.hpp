/* Copyright (c) 2027 bhgv
 * [GC:] EN: Bounded private codec operations shared by AVM2 and FRE.
 * RU: Ограниченные закрытые операции кодеков для AVM2 и FRE.
 */
#ifndef FVM_AVM2_BYTE_ARRAY_CODEC_HPP
#define FVM_AVM2_BYTE_ARRAY_CODEC_HPP
#include "byte_array.hpp"

namespace fvm_avm2
{


/* EN: Borrow nonempty input and empty output on the owner thread. Decode
 * when decompress is true. Select raw DEFLATE with raw, zlib otherwise.
 * Charge work and cap output at limit bytes. Discard output on failure.
 * No cursor change, callback, script exception or VM publication.
 * RU: Заимствовать непустой input и пустой output в потоке владельца.
 * Для decompress распаковать. raw выбирает DEFLATE, иначе zlib. Учесть
 * work, ограничить выход limit байтами. При отказе отбросить выход.
 * Без изменения курсора, обратного вызова, исключения AS и замены данных. */
FVM_Result transform_zlib(FVM_ExecutionWorkScope &work, Bytes &input,
    Bytes &output, size_t limit, bool decompress, bool raw);


/* EN: Same contract for LZMA-alone. The limit covers output and codec
 * scratch after accounting for the retained input. No external resources.
 * RU: Тот же договор для LZMA-alone. В limit входят выход и память кодека
 * после учёта входного массива. Внешние ресурсы не используются. */
FVM_Result transform_lzma(FVM_ExecutionWorkScope &work, const Bytes &input,
    Bytes &output, size_t limit, bool decompress);
}
#endif
