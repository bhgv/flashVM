/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise owner timer polling, queued ShaderJob pins and rollback.
 * RU: Проверить опрос таймера владельца, удержания ShaderJob и откат.
 */
#include "flashvm/flashvm.h"
#include "avm2_shared_native_fixture.hpp"
#include "flashvm/gc.h"
#include "flashvm/timers.h"
#include "flashvm/pbj.h"
#include "flashvm/pbj_info.h"
#include "../src/avm2/shader_job.hpp"
#include "../src/avm2/shader_job_async.hpp"
#include "../src/avm2/shader_value.hpp"
#include "../src/avm2/library_values.hpp"
#include "../src/avm2/byte_array.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include <cstdio>
#include <cstring>


namespace
{
using namespace fvm_avm2;
using namespace fvm_movieclip_storage;


/* EN: Report the failed lifecycle invariant.
 * RU: Сообщить о нарушенном инварианте жизненного цикла. */
bool check(bool good, const char *label)
{
    if (!good)
    {
        std::fprintf(stderr, "ShaderJob queue: %s\n", label);
    }
    return good;
}


/* [GC:] EN: Build a source-authored scalar literal shader and a raw output
 * target, then construct the job, all while temporary values are rooted.
 * The caller must root or enqueue the returned job before invoking GC.
 * RU: Построить исходный скалярный шейдер и сырую цель, затем задание,
 * удерживая временные значения. Вызывающий удерживает или ставит
 * возвращённое задание в очередь до вызова GC. */
bool make_job(FVM_Context *context, int width, FVM_Value &job, FVM_Value &target)
{
    const unsigned char code[] = {
        FVM_PBJ_OP_VERSION, 1, 0, 0, 0,
        FVM_PBJ_OP_PARAMETER, 2, FVM_PBJ_TYPE_FLOAT, 0, 0, 8, 'o', 0,
        FVM_PBJ_OP_LOAD, 0, 0, 0x80, 0x3f, 0x80, 0, 0
    };
    FVM_Value bytes;
    if (new_byte_array(context, 3, bytes) != FVM_OK)
    {
        return false;
    }
    FVM_ObjectRootScope retained(context, bytes.object);
    Bytes &wire = byte_array(context, bytes)->data;
    wire.assign(code, code + sizeof(code));
    FVM_Value args[4];
    if (construct_shader_value(context, NativeShader, 1, &bytes, args[0]) != FVM_OK)
    {
        return false;
    }
    FVM_ObjectRootScope shader_root(context, args[0].object);
    if (new_byte_array(context, 3, args[1]) != FVM_OK)
    {
        return false;
    }
    FVM_ObjectRootScope target_root(context, args[1].object);
    byte_array(context, args[1])->data.push_back(77);
    args[2] = number(width);
    args[3] = number(1);
    target = args[1];
    return construct_shader_job(context, 4, args, job) == FVM_OK;
}


/* EN: Query the actual pin counter, not a local bookkeeping flag.
 * RU: Прочитать фактический счётчик удержаний, а не локальный флаг. */
bool pins(FVM_Context *context, const FVM_Value &value, unsigned long wanted)
{
    unsigned long count = 0;
    return fvm_gc_pin_count(context, value.object, &count) == FVM_OK && count == wanted;
}


/* EN: Query readiness from the public host scheduler without executing work.
 * RU: Прочитать готовность через публичный планировщик хоста без вычислений. */
bool ready(FVM_Context *context, bool pending)
{
    unsigned long wait = 100;
    int actual = -1;
    return fvm_timers_next_delay(context, 100, &wait, &actual) == FVM_OK &&
        actual == (pending ? 1 : 0) && wait == (pending ? 0UL : 100UL);
}


/* EN: One public timer-owner poll; no ordinary scheduled timer is delivered.
 * RU: Один публичный опрос владельца; обычных таймеров не доставляется. */
bool poll(FVM_Context *context, FVM_Result expected)
{
    unsigned int delivered = 99;
    return fvm_timers_poll(context, &delivered) == expected && delivered == 0;
}


/* [GC:] EN: Real GC between owner polls, retargeting and private output.
 * RU: Настоящая GC между опросами, смена цели и частный выход. */
bool finish(FVM_Context *context, bool shared)
{
    FVM_Value job, target;
    if (!check(make_job(context, 130, job, target), "construct"))
    {
        return false;
    }
    ByteArray &bytes = *byte_array(context, target);
    const size_t result_size = 130 * sizeof(float);
    const size_t initial_size = shared ? result_size + 1 : 1;
    if (shared)
    {
        bytes.data.resize(initial_size);
        if (!check(avm2_test::share_native_fixture(bytes, byte_array_limit(context)), "shared target"))
        {
            return false;
        }
    }
    if (!check(start_shader_job_async(*job.object) == FVM_OK, "enqueue") ||
        !check(ready(context, true) && pins(context, job, 1) && pins(context, target, 1),
            "owner ready and both pins"))
    {
        return false;
    }
    job.object->indexed[LibraryFirst] = object(0);
    job.object->indexed[LibrarySecond] = object(0);
    unsigned long reclaimed = 0;
    if (!check(fvm_gc_collect(context, &reclaimed) == FVM_OK && reclaimed,
        "collect original shader while both pins survive") ||
        !check(poll(context, FVM_OK) && ready(context, true), "first slice"))
    {
        return false;
    }
    {
        ByteArrayWriteAccess access(bytes);
        Bytes &raw=access.data();
        if (!check(raw.size()==initial_size && raw[0]==77,"first slice stays private"))
        {
            return false;
        }
        if (shared)
        {
            raw[result_size]=99; // A late shared suffix write must survive the output prefix.
        }
    }
    if (!check(fvm_gc_collect(context, 0) == FVM_OK && poll(context, FVM_OK) && ready(context, true),
            "second slice after collection") ||
        !check(poll(context, FVM_OK) && ready(context, false) &&
            pins(context, job, 0) && pins(context, target, 0), "terminal pins dropped"))
    {
        return false;
    }
    ByteArrayReadAccess access(bytes);
    const Bytes &raw=access.data();
    return check(raw.size() == (shared ? result_size+1 : result_size) && raw[2] == 0x80 && raw[3] == 0x3f &&
        raw[result_size - 2] == 0x80 && raw[result_size - 1] == 0x3f &&
        (!shared || raw[result_size]==99) &&
        job.object->indexed[LibraryFifth].number == 1, "completed original target and preserved suffix");
}


/* [GC:] EN: Cancel halfway, then invalidate another target before publication.
 * The host sees the error; neither job retains pins nor writes its staging.
 * RU: Отменить в процессе, затем испортить другую цель до публикации.
 * Хост получает ошибку; задания не удерживают объекты и не пишут буфер. */
bool cancel_and_fail(FVM_Context *context)
{
    FVM_Value job, target;
    if (!check(make_job(context, 130, job, target) &&
        start_shader_job_async(*job.object) == FVM_OK && poll(context, FVM_OK),
        "admit cancellation case"))
    {
        return false;
    }
    const double progress = job.object->indexed[LibraryFifth].number;
    cancel_shader_job_async(*job.object);
    if (!check(progress > 0 && progress < 1 && ready(context, false) && pins(context, job, 0) &&
        pins(context, target, 0) && byte_array(context, target)->data[0] == 77 &&
        byte_array(context, target)->data.size() == 1, "mid-run cancellation"))
    {
        return false;
    }
    if (!check(make_job(context, 1, job, target) && start_shader_job_async(*job.object) == FVM_OK,
        "admit failure case"))
    {
        return false;
    }
    byte_array(context, target)->read_end = 0;
    return check(poll(context, FVM_INVALID_ARGUMENT) && ready(context, false) &&
        pins(context, job, 0) && pins(context, target, 0) && byte_array(context, target)->data.size() == 1 &&
        byte_array(context, target)->data[0] == 77 && job.object->indexed[LibraryFifth].number == 0,
        "revalidation failure releases pins and keeps target");
}


/* [GC:] EN: Queue staging uses the existing configured memory cap collectively.
 * Cancel releases the reservation and permits an equivalent job.
 * RU: Буферы очереди совместно учитывают существующий лимит памяти.
 * Отмена освобождает резерв и допускает равнозначное задание. */
bool reservation(FVM_Context *context)
{
    FVM_Value first, first_target, second, second_target;
    if (!check(make_job(context, 80000, first, first_target) &&
        start_shader_job_async(*first.object) == FVM_OK, "admit 640000 reserved bytes"))
    {
        return false;
    }
    if (!check(make_job(context, 80000, second, second_target), "construct second"))
    {
        return false;
    }
    FVM_ObjectRootScope retained(context, second.object);
    if (!check(start_shader_job_async(*second.object) == FVM_OUT_OF_MEMORY &&
        pins(context, second, 0) && pins(context, second_target, 0), "reject overcommitted snapshot"))
    {
        return false;
    }
    cancel_shader_job_async(*first.object);
    if (!check(start_shader_job_async(*second.object) == FVM_OK, "admit once reserve released"))
    {
        return false;
    }
    clear_shader_jobs(context);
    return check(ready(context, false) && pins(context, second, 0) && pins(context, second_target, 0),
        "clear releases the queue");
}

}


/* EN: Run native lifecycle checks, leaving a final admitted job for teardown.
 * RU: Проверить нативный жизненный цикл, оставив последнее задание для уничтожения. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    if (fvm_config_init(&config) != FVM_OK)
    {
        return 1;
    }
    config.memory_limit_bytes = 1024 * 1024;
    if (fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    FVM_Value job, target;
    const bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        finish(context,false) && finish(context,true) && cancel_and_fail(context) && reservation(context) &&
        make_job(context, 130, job, target) && start_shader_job_async(*job.object) == FVM_OK;
    if (context)
    {
        fvm_context_destroy(context);
    }
    fvm_runtime_destroy(runtime);
    if (ok)
    {
        std::puts("ShaderJob queue: local/shared output, public poll, GC, cancel, failure, reservation and teardown passed");
    }
    return ok ? 0 : 1;
}
