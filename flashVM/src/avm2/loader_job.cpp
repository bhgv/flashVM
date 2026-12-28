/* Copyright (c) 2026 bhgv
 * [GC:] EN: Publish Loader lifecycle events for complete buffers and streamed chunks.
 * RU: Доставлять события Loader для полных буферов и порций потока.
 */
#include "loader_job.hpp"
#include "loader_content.hpp"
#include "library_data_job.hpp"
#include "loader_scope.hpp"
#include "loader_source.hpp"
#include "loader_state.hpp"
#include "loader_stream.hpp"
#include "../core/execution_work_scope.hpp"

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;


/* EN/RU: See loader_job.hpp. / См. loader_job.hpp. */
unsigned long load_job_slot(LoadKind kind)
{
    return kind == DisplayLoad ? static_cast<unsigned long>(InfoJob) : static_cast<unsigned long>(DataOperation);
}


/* EN/RU: See loader_job.hpp. / См. loader_job.hpp. */
bool current_load_job(FVM_Object *job)
{
    return load_object(load_object(job, JobInfo), load_job_slot(load_job_kind(*job))) == job &&
        loader_scope_active(load_object(job, JobDomain));
}


/* [GC:] EN/RU: See loader_job.hpp. / См. loader_job.hpp. */
void release_load_job(FVM_Object *job)
{
    FVM_Object *info = load_object(job, JobInfo);
    const LoadKind kind = load_job_kind(*job);
    const unsigned long slot = load_job_slot(kind);
    if (load_object(info, slot) == job)
    {
        info->indexed[slot] = object(0);
        if (kind == URLStreamLoad)
        {
            fvm_value_boolean(&info->indexed[DataConnected], false);
        }
    }
    if (!load_slot(job, JobActive).boolean)
    {
        close_load_stream(*job);
        if (kind == URLStreamLoad)
        {
            trim_data_job(*job);
        }
    }
}

namespace
{


/* [GC:] EN: Protect one active job across script callbacks and retire on exit.
 * RU: Удерживать активный запрос во время вызовов скрипта и завершить при выходе. */
class LoadTurn
{
    FVM_Object *job_; /* Rooted by the active batch. */

  public:
    bool pending;    /* Another tick is needed to finish this stream. */


    /* EN: Mark the rooted job active. RU: Отметить удерживаемый job активным. */
    explicit LoadTurn(FVM_Object *job) : job_(job), pending(false)
    {
        fvm_value_boolean(&job_->indexed[JobActive], true);
    }


    /* EN: End the guarded step, including during exception unwinding.
     * RU: Завершить защищённый шаг, в том числе при исключении. */
    ~LoadTurn()
    {
        fvm_value_boolean(&job_->indexed[JobActive], false);
        if (!pending)
        {
            release_load_job(job_);
        }
    }
};


/* EN: Publish a canonical location in the receiver's managed string pool.
 * RU: Сохранить канонический путь в управляемых строках получателя. */
FVM_Result set_load_location(FVM_Object &info, const char *location)
{
    FVM_Value managed;
    const FVM_Result result = fvm_native_result(info.owner, fvm_value_string(&managed, location), &managed);
    if (result == FVM_OK)
    {
        info.indexed[InfoURL] = managed;
    }
    return result;
}


/* EN: Pass VM errors through and translate provider failures to ioError for job.
 * RU: Передать ошибки VM и преобразовать отказы поставщика в ioError для job. */
FVM_Result load_read_failure(FVM_Object *job, FVM_Result status, FVM_ExecutionWorkScope &work)
{
    if (status == FVM_OUT_OF_MEMORY || status == FVM_EXCEPTION)
    {
        return status;
    }
    return current_load_job(job) ?
        loader_dispatch(load_object(job, JobInfo), LoadError, 0, "Cannot read content from VFS", work) : FVM_OK;
}


/* [GC:] EN: Publish the byte counters and import only a complete, current source.
 * RU: Выдать счётчики и импортировать только полный источник текущего запроса. */
FVM_Result publish_prefix(FVM_Object *job, const FVM_SWFLibrarySource &source, size_t loaded,
                          size_t encoded, FVM_ExecutionWorkScope &work)
{
    FVM_Object &info = *load_object(job, JobInfo);
    info.indexed[InfoBytes] = number(static_cast<double>(loaded));
    info.indexed[InfoBytesTotal] = number(static_cast<double>(encoded));
    FVM_Result result = loader_progress(info, loaded, encoded, work);
    if (result != FVM_OK || !current_load_job(job) || loaded < encoded)
    {
        return result;
    }
    result = install_load_content(*job, source, work, load_stream_image(*job));
    if (result == FVM_OUT_OF_MEMORY || result == FVM_EXCEPTION)
    {
        return result;
    }
    if (!current_load_job(job))
    {
        return FVM_OK;
    }
    if (result != FVM_OK)
    {
        return loader_dispatch(&info, LoadError, 0, "Cannot initialize loaded content", work);
    }
    result = loader_dispatch(&info, LoadInit, encoded, 0, work);
    return result == FVM_OK && current_load_job(job) ?
        loader_dispatch(&info, LoadComplete, encoded, 0, work) : result;
}


/* [GC:] EN: Read a chunk and keep the provider open if another tick is necessary.
 * RU: Прочитать порцию и сохранить ресурс открытым, если нужен ещё один тик. */
FVM_Result advance_stream(FVM_Object *job, FVM_ExecutionWorkScope &work, LoadTurn &turn)
{
    FVM_Result result = work.step();
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_SWFLibrarySource source;
    std::memset(&source, 0, sizeof(source));
    size_t loaded = 0;
    size_t encoded = 0;
    result = prepare_load_stream(*job, work, encoded);
    if (result == FVM_OK)
    {
        result = read_load_stream(*job, loaded, encoded, source);
    }
    if (result == FVM_SWF_STREAM_PENDING)
    {
        turn.pending = current_load_job(job);
        return FVM_OK;
    }
    if (result != FVM_OK)
    {
        close_load_stream(*job);
        return load_read_failure(job, result, work);
    }
    result = publish_prefix(job, source, loaded, encoded, work);
    turn.pending = result == FVM_OK && current_load_job(job) && loaded < encoded;
    return result;
}
}


/* [GC:] EN/RU: See loader_job.hpp. / См. loader_job.hpp. */
FVM_Result advance_load_job(FVM_Object *job, FVM_ExecutionWorkScope &work)
{
    LoadTurn turn(job);
    if (!current_load_job(job))
    {
        return FVM_OK;
    }
    if (load_job_kind(*job) != DisplayLoad)
    {
        return advance_data_job(*job, work, turn.pending);
    }
    if (job->resource)
    {
        return advance_stream(job, work, turn);
    }
    FVM_Object *info = load_object(job, JobInfo);
    const FVM_Value input = load_slot(job, JobInput);
    const bool had_content = load_object(info, InfoContent) != 0;
    FVM_Result result = detach_load_content(info, &work);
    if (result == FVM_OK && had_content)
    {
        result = loader_dispatch(info, LoadUnload, 0, 0, work);
    }
    if (result != FVM_OK || input.type == FVM_VALUE_NULL || !current_load_job(job))
    {
        return result;
    }
    FVM_Value origin;
    result = read_load_origin(load_object(job, JobDomain), origin);
    if (result != FVM_OK)
    {
        return result;
    }
    info->indexed[InfoLoaderURL] = origin;
    info->indexed[InfoOwnerMovie] = load_slot(job, JobDomain);
    const ByteArray *memory = local_byte_array(info->owner, input);
    if (!memory)
    {
        info->indexed[InfoURL] = input;
    }
    result = loader_dispatch(info, LoadOpen, 0, 0, work);
    if (result != FVM_OK || !current_load_job(job))
    {
        return result;
    }
    if (!memory)
    {
        const char *location = 0;
        result = open_load_stream(*job, input, location);
        if (result == FVM_OK)
        {
            result = set_load_location(*info, location);
            return result == FVM_OK ? advance_stream(job, work, turn) : result;
        }
        if (result != FVM_UNSUPPORTED)
        {
            return load_read_failure(job, result, work);
        }
    }
    LoadSource source;
    result = read_source(load_object(job, JobDomain), input, memory, source);
    if (result != FVM_OK)
    {
        return load_read_failure(job, result, work);
    }
    if (!memory)
    {
        result = set_load_location(*info, source.value.location);
    }
    return result == FVM_OK ? publish_prefix(job, source.value, source.value.size, source.value.size, work) : result;
}
}
