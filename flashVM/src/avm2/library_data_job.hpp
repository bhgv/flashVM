/* Copyright (c) 2026 bhgv
 * [GC:] EN: Retain the state of a queued URL data transfer.
 * RU: Удерживать состояние запроса URL в очереди.
 */
#ifndef FVM_AVM2_LIBRARY_DATA_JOB_HPP
#define FVM_AVM2_LIBRARY_DATA_JOB_HPP
#include "library_values.hpp"
#include "loader_state.hpp"

namespace fvm_avm2
{

enum DataSlot
{
    DataValue = LibraryFirst,        /* Result or private URLStream ByteArray. */
    DataFormat = LibrarySecond,      /* URLLoader result format. */
    DataCount = LibraryThird,         /* Count of confirmed source bytes. */
    DataOperation = LibraryFourth,   /* Latest queued job, or null. */
    DataConnected = LibraryFifth,     /* URLStream has opened and can receive bytes. */
    DataTotal = LibraryFifth + 1     /* Length announced by the source. */
};


/* [GC:] EN: Advance the rooted URL transfer once. Set pending if still current
 * and waiting for bytes. Deliver callbacks on the owner under work.
 * RU: Продвинуть удерживаемый запрос URL на один шаг. Установить pending,
 * если действующий запрос ждёт байты. Доставить события у владельца с бюджетом work. */
FVM_Result advance_data_job(FVM_Object &job, FVM_ExecutionWorkScope &work, bool &pending);


/* [GC:] EN: Withdraw visibility of the private stream tail when its job stops.
 * Called after the provider no longer borrows that buffer.
 * RU: Убрать недоступный хвост буфера, когда запрос завершён и поставщик
 * больше не заимствует буфер. */
void trim_data_job(FVM_Object &job);

}
#endif
