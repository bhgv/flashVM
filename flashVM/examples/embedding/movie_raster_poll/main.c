/* Copyright (c) 2026 bhgv
 * EN: Public C90 capture and atomic polled replay, independent of the VM.
 * RU: Публичный C90 захват и атомарный вывод с опросом независимо от VM.
 */
#include "flashvm/movie_raster.h"
#include "flashvm/execution_mode.h"
#include "flashvm/standard.h"
#include "flashvm/swf.h"
#include "flashvm/gc.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


#if defined(NO_GRAPHICS)
int main(void)
{
    puts("Requires an AGG or Cairo raster backend");
    return 77;
}
#else
typedef struct PollState
{
    size_t calls;    /* EN: Seen samples. / RU: Увиденные отсчёты. */
    size_t stop_at;  /* EN: First refused sample. / RU: Первый отклонённый отсчёт. */
} PollState;


/* EN: Refuse the selected sample, before it is evaluated.
 * RU: Отклонить указанный отсчёт до вычисления. */
static FVM_Result sample_poll(void *opaque, size_t completed, size_t total)
{
    PollState *state = (PollState *)opaque;
    if (completed != state->calls || completed >= total)
    {
        return FVM_INVALID_ARGUMENT;
    }
    ++state->calls;
    return completed == state->stop_at ? FVM_ERROR : FVM_OK;
}


/* EN: Load the source-built movie in one engine and capture an owned job.
 * Destroy the VM before replay; the job keeps no managed image reference.
 * RU: Загрузить фильм из исходника одним движком и записать собственную задачу.
 * Уничтожить VM до воспроизведения; запись не держит управляемые изображения. */
static FVM_Result capture(const unsigned char *swf, size_t size,
    FVM_ExecutionMode mode, FVM_MovieRaster **job)
{
    FVM_Config config;
    FVM_Runtime *runtime = NULL;
    FVM_Context *context = NULL;
    FVM_Object *root = NULL;
    FVM_ExecutionStats stats;
    const FVM_Affine view = {1, 0, 0, 1, 0, 0};
    const FVM_RasterColor clear = {0, 0, 0, 0};
    FVM_Result status = fvm_config_init(&config);
    if (status == FVM_OK)
    {
        status = fvm_runtime_create(&config, &runtime);
    }
    if (status == FVM_OK)
    {
        status = fvm_context_create(runtime, &context);
    }
    if (status == FVM_OK)
    {
        status = fvm_execution_set_mode(context, mode, 0);
    }
    if (status == FVM_OK)
    {
        status = fvm_load_memory(context, swf, size);
    }
    if (status == FVM_OK)
    {
        status = fvm_standard_install(context);
    }
    if (status == FVM_OK)
    {
        status = fvm_swf_root(context, &root);
    }
    if (status == FVM_OK)
    {
        status = fvm_movieclip_advance(context, root, 1);
    }
    if (status == FVM_OK)
    {
        status = fvm_gc_collect(context, 0);
    }
    stats.struct_size = sizeof(stats);
    if (status == FVM_OK)
    {
        status = fvm_execution_get_stats(context, &stats);
    }
    if (status == FVM_OK && mode == FVM_EXECUTION_JIT &&
        (!stats.native_entries || stats.interpreter_entries || stats.fallbacks))
    {
        status = FVM_ERROR;
    }
    if (status == FVM_OK)
    {
        status = fvm_movie_raster_capture(context, root, &view, 6, 3, clear, job);
    }
    if (context)
    {
        fvm_context_destroy(context);
    }
    if (runtime)
    {
        fvm_runtime_destroy(runtime);
    }
    if (status == FVM_OK)
    {
        printf("capture mode %d native %lu\n", (int)mode, stats.native_entries);
    }
    return status;
}


/* EN: Observe a preparation refusal and the sample operation bound.
 * RU: Наблюдать отказ подготовки и верхнюю оценку команд отсчёта. */
typedef struct WorkState
{
    size_t prepared; /* EN: Visited preparation units. / RU: Посещённые единицы подготовки. */
    size_t samples;  /* EN: Visited output samples. / RU: Посещённые выходные отсчёты. */
    int cancel;      /* EN: Refuse compilation when set. / RU: При установке отказать компиляции. */
} WorkState;


/* EN: Refuse at the second compiled record, before any sample can run.
 * RU: Отказать на второй записи компиляции, до первого отсчёта. */
static FVM_Result prepare_poll(void *opaque, FVM_PbjPrepareStage stage, size_t completed, size_t total)
{
    WorkState *state = (WorkState *)opaque;
    if (completed >= total)
    {
        return FVM_INVALID_ARGUMENT;
    }
    ++state->prepared;
    return state->cancel && stage == FVM_PBJ_PREPARE_COMPILE && completed == 1 ? FVM_ERROR : FVM_OK;
}


/* EN: The original sampler has one operation and three extended samples.
 * RU: Исходный семплер имеет одну команду и три отсчёта расширенного выхода. */
static FVM_Result work_sample(void *opaque, size_t completed, size_t total, size_t operations)
{
    WorkState *state = (WorkState *)opaque;
    if (completed != state->samples || total != 3 || operations != 1)
    {
        return FVM_INVALID_ARGUMENT;
    }
    ++state->samples;
    return FVM_OK;
}


/* EN: Verify failure leaves every destination byte unchanged, then replay.
 * RU: Проверить сохранность всех байтов назначения при отказе, затем повторить. */
static int draw(FVM_MovieRaster *job)
{
    unsigned char pixels[84], original[84];
    FVM_RasterSurface target;
    PollState probe = {0, 2};
    WorkState work = {0, 0, 1};
    target.pixels = pixels;
    target.width = 6;
    target.height = 3;
    target.stride = 28;
    memset(pixels, 77, sizeof(pixels));
    memcpy(original, pixels, sizeof(pixels));
    if (fvm_movie_raster_draw_shader_poll(job, &target, 4096, sample_poll, &probe) != FVM_ERROR ||
        probe.calls != 3 || memcmp(pixels, original, sizeof(pixels)) != 0)
    {
        return 0;
    }
    printf("refused sample %lu: frame unchanged\n", (unsigned long)probe.stop_at);
    if (fvm_movie_raster_draw_shader_work_poll(job, &target, 4096, prepare_poll, work_sample, &work) != FVM_ERROR ||
        work.prepared != 12 || work.samples || memcmp(pixels, original, sizeof(pixels)) != 0)
    {
        return 0;
    }
    puts("refused compile record 1: frame unchanged");
    work.prepared = 0;
    work.cancel = 0;
    if (fvm_movie_raster_draw_shader_work_poll(job, &target, 4096, prepare_poll, work_sample, &work) != FVM_OK ||
        work.prepared != 16 || work.samples != 3 || pixels[36] != 255 || pixels[39] != 255 ||
        pixels[40] != 255 || pixels[43] != 255 || pixels[47] != 0 ||
        pixels[24] != 77 || pixels[52] != 77 || pixels[80] != 77)
    {
        return 0;
    }
    puts("completed: two red pixels; transparent extension and padding");
    puts("work: 16 preparation units, three samples of one operation");
    return 1;
}


/* EN: Accept a compiled movie or the existing ASC reference runner contract.
 * RU: Принять собранный фильм либо аргументы существующего раннера ASC. */
int main(int argc, char **argv)
{
    const char *path = argc == 2 ? argv[1] :
        argc == 5 && strcmp(argv[1], "--reference") == 0 ? argv[2] : NULL;
    FILE *file;
    long length;
    unsigned char *bytes;
    int success = 0;
    FVM_MovieRaster *job = NULL;
    /* EN: A source-only build without configured ASC can explicitly skip CTest.
     * RU: Сборка только из исходников без настроенного ASC явно пропускает CTest. */
    if (argc == 1)
    {
        puts("SKIP: build a movie with ASC or set FVM_RUFFLE_ASC_ROOT for CTest");
        return 77;
    }
    if (!path)
    {
        fprintf(stderr, "usage: movie_raster_poll movie.swf\n");
        return 1;
    }
    file = fopen(path, "rb");
    if (!file)
    {
        return 1;
    }
    if (fseek(file, 0, SEEK_END) != 0 || (length = ftell(file)) <= 0 ||
        length > 1024L * 1024L || fseek(file, 0, SEEK_SET) != 0)
    {
        fclose(file);
        return 1;
    }
    bytes = (unsigned char *)malloc((size_t)length);
    if (!bytes || fread(bytes, 1, (size_t)length, file) != (size_t)length)
    {
        free(bytes);
        fclose(file);
        return 1;
    }
    fclose(file);
    if (capture(bytes, (size_t)length, FVM_EXECUTION_INTERPRETER, &job) == FVM_OK && draw(job))
    {
        success = 1;
    }
    fvm_movie_raster_destroy(job);
    job = NULL;
    if (success && fvm_jit_available())
    {
        success = capture(bytes, (size_t)length, FVM_EXECUTION_JIT, &job) == FVM_OK && draw(job);
        fvm_movie_raster_destroy(job);
    }
    free(bytes);
    return success ? 0 : 1;
}
#endif
