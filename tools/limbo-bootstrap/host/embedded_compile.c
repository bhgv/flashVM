/* Copyright (c) 2026 bhgv
 * EN: Run the complete retained compiler inside DisVM with job-local ownership.
 * RU: Выполнить полный сохранённый компилятор внутри DisVM с изоляцией заданий.
 */
#include "embedded_internal.h"
#include <fenv.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

extern unsigned char limbo_state_begin[], limbo_state_end[]; /* Linker-owned writable compiler range. */
extern void limbo_retained_main(int, char **); /* Existing compiler driver, including implicit script entry. */

__thread LimboEmbeddedJob *limbo_embedded_job; /* Thread-local native activation. */
static pthread_mutex_t state_lock __attribute__((section(".limbo_bridge"))) = PTHREAD_MUTEX_INITIALIZER;


/* EN: Return through the active job without terminating the DisVM process.
 * RU: Вернуть управление активному заданию без завершения процесса DisVM. */
void limbo_embedded_stop(int status)
{
    limbo_embedded_job->status = status;
    longjmp(limbo_embedded_job->exit, 1);
}


/* EN: Release compiler globals while a VFS provider services the input.
 * The provider may depend on another compiler job in this same DisVM.
 * RU: Освободить состояние компилятора на время чтения через VFS. Провайдер
 * может ожидать другую сборку в том же DisVM. */
uint32_t limbo_embedded_read(const char *path, unsigned char *data)
{
    LimboEmbeddedJob *job = limbo_embedded_job;
    if (job->cancelled && job->cancelled(job->owner))
    {
        limbo_embedded_stop(LimboEmbeddedStopped);
    }
    const size_t size = (size_t)((uintptr_t)limbo_state_end - (uintptr_t)limbo_state_begin);
    memcpy(job->suspended + size, limbo_state_begin, size);
    memcpy(limbo_state_begin, job->suspended, size);
    pthread_mutex_unlock(&state_lock);
    uint32_t length = job->read(job->owner, path, data);
    pthread_mutex_lock(&state_lock);
    memcpy(limbo_state_begin, job->suspended + size, size);
    if (job->cancelled && job->cancelled(job->owner))
    {
        limbo_embedded_stop(LimboEmbeddedStopped);
    }
    return length;
}


/* EN: Publish complete products in ordinary libc allocations owned by DisVM.
 * RU: Передать полные результаты в обычных выделениях, принадлежащих DisVM. */
static int publish(const LimboEmbeddedJob *job, LimboEmbeddedResult *result)
{
    const LimboEmbeddedBuffer *image = job->products;
    const LimboEmbeddedBuffer *symbols = image + 1;
    if (!image->size || !symbols->size)
    {
        return LimboEmbeddedResource;
    }
    result->image = __real_malloc(image->size);
    result->symbols = __real_malloc(symbols->size);
    if (!result->image || !result->symbols)
    {
        __real_free(result->image);
        __real_free(result->symbols);
        result->image = result->symbols = NULL;
        return LimboEmbeddedResource;
    }
    memcpy(result->image, image->bytes, image->size);
    memcpy(result->symbols, symbols->bytes, symbols->size);
    result->image_size = image->size;
    result->symbols_size = symbols->size;
    return LimboEmbeddedOk;
}


/* EN: Run the driver's normal translation on a logical absolute path. Existing
 * debug and script flags are part of the production compiler contract.
 * RU: Выполнить штатную трансляцию по логическому абсолютному пути. Флаги
 * отладки и скриптов сохраняют контракт действующего компилятора. */
static void compile(const char *path, int optimize, int script)
{
    char *args[12];
    int count = 0;
    args[count++] = "limbo";
    args[count++] = "-g";
    if (optimize)
    {
        args[count++] = "-O";
    }
    if (script)
    {
        args[count++] = "-C";
        args[count++] = "-i";
    }
    args[count++] = "-I";
    args[count++] = LIMBO_WORKSPACE_SDK;
    args[count++] = "-o";
    args[count++] = "/result.dis";
    args[count++] = (char *)path;
    args[count] = NULL;
    limbo_retained_main(count, args);
}


/* EN/RU: See embedded.h. / См. embedded.h. */
int limbo_embedded_compile(const char *path, int optimize, int script, LimboEmbeddedRead read,
    LimboEmbeddedCancelled cancelled, void *owner, LimboEmbeddedResult *result)
{
    memset(result, 0, sizeof(*result));
    result->offset = -1;
    if (limbo_embedded_job || !path || path[0] != '/' || !read)
    {
        return LimboEmbeddedResource;
    }
    const size_t size = (size_t)((uintptr_t)limbo_state_end - (uintptr_t)limbo_state_begin);
    LimboEmbeddedJob *job = __real_malloc(sizeof(*job));
    if (!job)
    {
        return LimboEmbeddedResource;
    }
    memset(job, 0, sizeof(*job));
    job->suspended = __real_malloc(size * 2);
    if (!job->suspended)
    {
        __real_free(job);
        return LimboEmbeddedResource;
    }
    job->read = read;
    job->cancelled = cancelled;
    job->owner = owner;
    job->result = result;
    job->status = LimboEmbeddedBackend;

    fenv_t original_fp;
    int restore_fp = fegetenv(&original_fp) == 0;
    pthread_mutex_lock(&state_lock);
    memcpy(job->suspended, limbo_state_begin, size);
    limbo_embedded_job = job;
    if (!setjmp(job->exit))
    {
        compile(path, optimize, script);
    }
    int status = job->status;
    if (job->cancelled && job->cancelled(job->owner))
    {
        status = LimboEmbeddedStopped;
    }
    if (status == LimboEmbeddedOk)
    {
        status = publish(job, result);
    }
    limbo_embedded_release_heap();
    limbo_embedded_job = NULL;
    memcpy(limbo_state_begin, job->suspended, size);
    pthread_mutex_unlock(&state_lock);
    if (restore_fp)
    {
        fesetenv(&original_fp);
    }
    __real_free(job->suspended);
    __real_free(job);
    return status;
}
