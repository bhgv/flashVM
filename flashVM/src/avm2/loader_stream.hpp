/* Copyright (c) 2026 bhgv
 * [GC:] EN: Retain an incremental transfer on one rooted Loader job.
 * RU: Удерживать поэтапную передачу в одном запросе Loader.
 */
#ifndef FVM_AVM2_LOADER_STREAM_HPP
#define FVM_AVM2_LOADER_STREAM_HPP
#include "flashvm/swf.h"
#include "flashvm/value.h"

namespace fvm_avm2
{


/* EN: Open the counted URL on the owner. UNSUPPORTED selects the legacy reader.
 * On success job owns the host lease and budgeted byte buffer until release.
 * RU: Открыть URL заданной длины у владельца. UNSUPPORTED выбирает старый
 * обработчик. При успехе job владеет ресурсом и учтённым буфером до освобождения. */
FVM_Result open_load_stream(FVM_Object &job, const FVM_Value &url);


/* EN: Let the provider fill one prefix of the remaining buffer on the owner.
 * Publish the encoded loaded and total counts and borrowed canonical source.
 * Use source bytes only once loaded equals the encoded total.
 * RU: Дать провайдеру заполнить один префикс оставшегося буфера у владельца.
 * При успехе вернуть счётчики закодированных байтов loaded и total и
 * заимствованный канонический источник. Использовать байты при loaded == total. */
FVM_Result read_load_stream(FVM_Object &job, size_t &loaded, size_t &encoded, FVM_SWFLibrarySource &source);


/* [GC:] EN: Return the buffer budget and end the lease on the VM owner.
 * Safe to call for a job without an open stream or after a prior close.
 * RU: Вернуть бюджет буфера и закончить заимствование у владельца VM.
 * Допустимо для запроса без потока и после его закрытия. */
void close_load_stream(FVM_Object &job);
}
#endif
