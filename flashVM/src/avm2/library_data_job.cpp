/* Copyright (c) 2026 bhgv
 * [GC:] EN: Publish confirmed VFS data through URLLoader and URLStream.
 * RU: Выдавать подтверждённые данные VFS через URLLoader и URLStream.
 */
#include "library_data_job.hpp"
#include "core_members.hpp"
#include "loader_job.hpp"
#include "loader_source.hpp"
#include "loader_stream.hpp"
#include "url_variables.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../swf/format_constants.h"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Return the private ByteArray rooted by the job until retirement (binary URLLoader exposes it only at completion).
 * RU: Вернуть закрытую ByteArray до завершения запроса (URLLoader открывает двоичный результат только при завершении). */
ByteArray &data_buffer(FVM_Object &job)
{
    return *byte_array(job.owner, load_slot(&job, JobTarget));
}


/* [GC:] EN: Record the known extent and publish OPEN once for this rooted job.
 * RU: Записать известную длину и один раз доставить OPEN для запроса. */
FVM_Result data_opened(FVM_Object &job, size_t total, FVM_ExecutionWorkScope &work)
{
    FVM_Object &receiver = *load_object(&job, JobInfo);
    receiver.indexed[DataTotal] = number(static_cast<double>(total));
    fvm_value_boolean(&job.indexed[JobOpened], true);
    fvm_value_boolean(&receiver.indexed[DataConnected], load_job_kind(job) == URLStreamLoad);
    return loader_dispatch(&receiver, LoadOpen, 0, 0, work);
}


/* [GC:] EN: Report source/format errors to the current receiver. Fatal errors
 * from the allocator or script flow back to the owner tick.
 * RU: Сообщить о сбоях источника и формата текущему получателю. Ошибки
 * выделения и исключения скрипта вернуть циклу владельца. */
FVM_Result data_failure(FVM_Object &job, FVM_Result status, FVM_ExecutionWorkScope &work)
{
    if (status == FVM_OUT_OF_MEMORY || status == FVM_EXCEPTION)
    {
        return status;
    }
    if (!current_load_job(&job))
    {
        return FVM_OK;
    }
    FVM_Object &receiver = *load_object(&job, JobInfo);
    release_load_job(&job);
    return loader_dispatch(&receiver, LoadError, 0, "Cannot load URL data from VFS", work);
}


/* [GC:] EN: Decode the finished buffer using the receiver's current format.
 * Hold the managed string and parsed fields across allocation.
 * RU: Декодировать полный буфер в текущий формат. Удерживать строку
 * и разобранные поля при выделении памяти. */
FVM_Result decode_data(FVM_Object &job, FVM_Object &receiver, FVM_ExecutionWorkScope &work)
{
    const FVM_Value format = load_slot(&receiver, DataFormat);
    if (core_name(format, "binary"))
    {
        receiver.indexed[DataValue] = load_slot(&job, JobTarget);
        return FVM_OK;
    }
    const Bytes &data = data_buffer(job).data;
    FVM_Result result = charge_byte_array(work, data.size());
    if (result != FVM_OK)
    {
        return result;
    }
    fvm_detail::vector<FVM_Value> values(2);
    FVM_ValueVectorRootScope roots(job.owner, values);
    const char *text = data.empty() ? "" : reinterpret_cast<const char *>(data.begin());
    result = fvm_native_result(job.owner, fvm_value_string_bytes(&values[0], text, data.size()), &values[0]);
    if (result == FVM_OK && core_name(format, "variables"))
    {
        result = new_url_variables(job.owner, work, values[0], values[1]);
    }
    else
    {
        values[1] = values[0];
    }
    if (result == FVM_OK)
    {
        receiver.indexed[DataValue] = values[1];
    }
    return result;
}


/* [GC:] EN: Publish the confirmed counts and let URLStream read the prefix.
 * After the final progress callback, publish the final result and retire job.
 * RU: Выдать подтверждённые счётчики и сделать префикс доступным URLStream.
 * После последнего прогресса выдать результат и завершить запрос. */
FVM_Result publish_data(FVM_Object &job, size_t loaded, size_t total, FVM_ExecutionWorkScope &work)
{
    FVM_Object &receiver = *load_object(&job, JobInfo);
    receiver.indexed[DataCount] = number(static_cast<double>(loaded));
    const bool streaming = load_job_kind(job) == URLStreamLoad;
    if (streaming)
    {
        data_buffer(job).read_end = loaded;
    }
    const FVM_Result progress = loaded ? loader_progress(receiver, loaded, total, work) : FVM_OK;
    if (progress != FVM_OK || !current_load_job(&job) || loaded < total)
    {
        return progress;
    }
    const FVM_Result result = streaming ? FVM_OK : decode_data(job, receiver, work);
    if (result != FVM_OK)
    {
        return result == FVM_INVALID_ARGUMENT ? data_failure(job, result, work) : result;
    }
    release_load_job(&job);
    return loader_dispatch(&receiver, LoadComplete, loaded, 0, work);
}


/* [GC:] EN: Use a complete-buffer provider when it declined to stream this URL.
 * Copy the borrowed bytes only while this job is still current.
 * RU: Воспользоваться поставщиком полного буфера, если поток недоступен.
 * Скопировать заимствованные байты, только пока запрос действует. */
FVM_Result read_buffered(FVM_Object &job, FVM_ExecutionWorkScope &work)
{
    LoadSource source;
    FVM_Result result = read_source(load_object(&job, JobDomain), load_slot(&job, JobInput), 0, source, true);
    if (result != FVM_OK)
    {
        return data_failure(job, result, work);
    }
    if (!current_load_job(&job))
    {
        return FVM_OK;
    }
    const size_t size = source.value.size;
    const size_t configured = job.owner->runtime->config.memory_limit_bytes;
    if (size > (configured ? configured : FVM_SWF_DEFAULT_LIMIT) || size > 0xffffffffUL)
    {
        return data_failure(job, FVM_INVALID_ARGUMENT, work);
    }
    result = data_opened(job, size, work);
    if (result != FVM_OK || !current_load_job(&job))
    {
        return result;
    }
    result = charge_byte_array(work, size);
    if (result != FVM_OK)
    {
        return result;
    }
    ByteArray &buffer = data_buffer(job);
    buffer.data.resize(size);
    if (size)
    {
        std::memcpy(buffer.data.begin(), source.value.bytes, size);
    }
    return publish_data(job, size, size, work);
}
}


/* [GC:] EN/RU: See library_data_job.hpp. / См. library_data_job.hpp. */
FVM_Result advance_data_job(FVM_Object &job, FVM_ExecutionWorkScope &work, bool &pending)
{
    FVM_Result result = work.step();
    if (result != FVM_OK)
    {
        return result;
    }
    if (!job.resource)
    {
        const char *location = 0;
        result = open_load_stream(job, load_slot(&job, JobInput), location);
        if (!current_load_job(&job))
        {
            return FVM_OK;
        }
        if (result == FVM_UNSUPPORTED)
        {
            return read_buffered(job, work);
        }
        if (result != FVM_OK)
        {
            return data_failure(job, result, work);
        }
    }
    size_t total = 0;
    result = prepare_load_stream(job, work, total);
    if (result == FVM_OK && current_load_job(&job) && !load_slot(&job, JobOpened).boolean)
    {
        result = data_opened(job, total, work);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (!current_load_job(&job))
    {
        return FVM_OK;
    }
    size_t loaded = 0;
    if (result == FVM_OK)
    {
        FVM_SWFLibrarySource source;
        result = read_load_stream(job, loaded, total, source);
    }
    if (result == FVM_SWF_STREAM_PENDING)
    {
        pending = current_load_job(&job);
        return FVM_OK;
    }
    if (result != FVM_OK)
    {
        return data_failure(job, result, work);
    }
    if (!current_load_job(&job))
    {
        return FVM_OK;
    }
    result = publish_data(job, loaded, total, work);
    pending = result == FVM_OK && loaded < total && current_load_job(&job);
    return result;
}


/* [GC:] EN/RU: See library_data_job.hpp. / См. library_data_job.hpp. */
void trim_data_job(FVM_Object &job)
{
    ByteArray &buffer = data_buffer(job);
    if (!buffer.read_end)
    {
        Bytes empty;
        buffer.data.swap(empty);
    }
    else if (buffer.read_end < buffer.data.size())
    {
        buffer.data.resize(buffer.read_end);
    }
}
}
