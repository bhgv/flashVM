/* Copyright (c) 2026 bhgv
 * [GC:] EN: Retain an incremental transfer on one rooted Loader job.
 * RU: Удерживать поэтапную передачу в одном запросе Loader.
 */
#ifndef FVM_AVM2_LOADER_STREAM_HPP
#define FVM_AVM2_LOADER_STREAM_HPP
#include "flashvm/swf.h"
#include "flashvm/value.h"

class FVM_BitmapStream;
class FVM_ExecutionWorkScope;

namespace fvm_avm2
{
class Script;


/* [GC:] EN: Transfer a completed job's input to LoaderInfo, copying borrowed input under work.
 * RU: Передать завершённый ввод в LoaderInfo. Копирование заимствованных данных учитывается в work. */
FVM_Result keep_loader_bytes(FVM_Object &job, const FVM_SWFLibrarySource &source, FVM_ExecutionWorkScope &work);


/* [GC:] EN: Return an isolated ByteArray for the calling script or null before initialization.
 * RU: Вернуть независимый ByteArray для вызывающего скрипта либо null до инициализации. */
FVM_Result read_loader_bytes(Script &script, FVM_Object &info, FVM_Value &out);


/* EN: Open the counted URL on the owner. UNSUPPORTED selects the legacy reader.
 * On success job owns the lease through release and location borrows its path.
 * RU: Открыть URL заданной длины у владельца. UNSUPPORTED выбирает старый
 * обработчик. При успехе job владеет ресурсом до освобождения, location
 * заимствует его путь. */
FVM_Result open_load_stream(FVM_Object &job, const FVM_Value &url, const char *&location);


/* EN: Confirm the source extent and reserve its buffer, or return PENDING.
 * Raw data can have zero length. Charge its allocation to work.
 * RU: Подтвердить длину источника и выделить буфер либо вернуть PENDING.
 * Данные могут иметь нулевую длину. Учесть выделение в бюджете work. */
FVM_Result prepare_load_stream(FVM_Object &job, FVM_ExecutionWorkScope &work, size_t &encoded);


/* EN: Let the provider fill one prefix of the remaining buffer on the owner.
 * Publish the encoded loaded and total counts and borrowed canonical source.
 * Return PENDING for asynchronous metadata or reads without a confirmed prefix.
 * The caller must prepare the stream first. Use source bytes only at completion.
 * RU: Дать провайдеру заполнить один префикс оставшегося буфера у владельца.
 * При успехе вернуть счётчики закодированных байтов loaded и total и
 * заимствованный канонический источник. При ожидании метаданных или порции
 * вернуть PENDING. Сначала подготовить поток. Использовать байты при loaded == total. */
FVM_Result read_load_stream(FVM_Object &job, size_t &loaded, size_t &encoded, FVM_SWFLibrarySource &source);


/* EN: Borrow the image decoder from job until its stream lease ends, or return null.
 * RU: Заимствовать декодер изображения до завершения потока job либо вернуть null. */
const FVM_BitmapStream *load_stream_image(const FVM_Object &job);


/* [GC:] EN: Return the buffer budget and end the lease on the VM owner.
 * Safe to call for a job without an open stream or after a prior close.
 * RU: Вернуть бюджет буфера и закончить заимствование у владельца VM.
 * Допустимо для запроса без потока и после его закрытия. */
void close_load_stream(FVM_Object &job);
}
#endif
