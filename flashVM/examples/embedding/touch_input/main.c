/* Copyright (c) 2026 bhgv
 * EN: Drive two explicit contacts from a portable C90 host.
 * RU: Доставить два явных касания из переносимого хоста C90.
 */
#include "flashvm/touch.h"
#include "flashvm/input_queue.h"
#include "flashvm/avm2_api_profile.h"
#include "flashvm/avm1.h"
#include "flashvm/movieclip.h"
#include "flashvm/standard.h"
#include "flashvm/swf.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* EN: Read a source-built movie, with a bounded file size in this tutorial.
 * RU: Прочитать собранный из исходника фильм с ограниченным размером. */
static FVM_Result read_movie(FVM_Context *context, const char *path)
{
    FILE *file;
    long size;
    unsigned char *data;
    FVM_Result result = FVM_ERROR;
    file = fopen(path, "rb");
    if (!file)
    {
        return FVM_NOT_FOUND;
    }
    if (!fseek(file, 0, SEEK_END) && (size = ftell(file)) > 0 &&
        size <= 64L * 1024L * 1024L && !fseek(file, 0, SEEK_SET))
    {
        data = (unsigned char *)malloc((size_t)size);
        if (!data)
        {
            result = FVM_OUT_OF_MEMORY;
        }
        else
        {
            if (fread(data, 1, (size_t)size, file) == (size_t)size)
            {
                result = fvm_load_memory(context, data, (size_t)size);
            }
            free(data);
        }
    }
    fclose(file);
    return result;
}


/* EN: Print counted script trace messages; their lifetime ends on return.
 * RU: Печатать строки trace известной длины; срок их жизни — этот вызов. */
static FVM_Result trace(FVM_Context *context, FVM_Object *receiver,
                        unsigned int count, const FVM_Value *args, FVM_Value *out, void *data)
{
    (void)context;
    (void)receiver;
    (void)out;
    (void)data;
    if (count != 1 || args[0].type != FVM_VALUE_STRING)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fwrite(args[0].string, 1, fvm_value_string_size(args), stdout);
    puts("");
    return FVM_OK;
}


/* EN: The caller owns contact identity and explicitly sends every phase.
 * RU: Идентичность контакта у хоста; он явно посылает каждую фазу. */
static FVM_Result submit(FVM_Context *context, FVM_TouchPhase phase,
                         const FVM_TouchSample *sample, int queued)
{
    return queued ? fvm_input_enqueue_touch(context, phase, sample) :
                    fvm_input_dispatch_touch(context, phase, sample);
}


static FVM_Result contacts(FVM_Context *context, int queued)
{
    FVM_TouchSample a, b;
    FVM_Result result;
    a.struct_size = (unsigned long)sizeof(a);
    a.point_id = 11;
    a.primary = 1;
    a.stage_x = 30;
    a.stage_y = 40;
    a.size_x = 4;
    a.size_y = 6;
    a.pressure = 0.5;
    b = a;
    b.point_id = 22;
    b.primary = 0;
    b.stage_x = 110;
    b.stage_y = 60;

    result = submit(context, FVM_TOUCH_EVENT_BEGIN, &a, queued);
    if (result == FVM_OK)
    {
        result = submit(context, FVM_TOUCH_EVENT_BEGIN, &b, queued);
    }
    if (result == FVM_OK)
    {
        a.stage_x += 2;
        a.stage_y += 4;
        result = submit(context, FVM_TOUCH_EVENT_MOVE, &a, queued);
    }
    if (result == FVM_OK)
    {
        result = submit(context, FVM_TOUCH_EVENT_END, &b, queued);
    }
    if (result == FVM_OK)
    {
        result = submit(context, FVM_TOUCH_EVENT_END, &a, queued);
    }
    if (result == FVM_OK && queued)
    {
        unsigned int processed = 0;
        result = fvm_input_pump(context, 0, &processed);
        if (result == FVM_OK && processed != 5)
        {
            result = FVM_ERROR;
        }
    }
    return result;
}


int main(int argc, char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    FVM_Object *root = 0;
    FVM_Result result;
    unsigned long points = 0;
    FVM_MultitouchMode requested;
    int first = 1;
    int queued = argc > 1 && strcmp(argv[1], "--queued") == 0;

    if (queued)
    {
        ++first;
    }
    if (argc != first && argc != first + 1)
    {
        fprintf(stderr, "usage: %s [--queued] [movie.swf]\n", argv[0]);
        return EXIT_FAILURE;
    }
    result = fvm_config_init(&config);
    if (result == FVM_OK)
    {
        result = fvm_runtime_create(&config, &runtime);
    }
    if (result == FVM_OK)
    {
        result = fvm_context_create(runtime, &context);
    }
    if (result == FVM_OK)
    {
        result = fvm_context_set_avm2_api_profile(context, FVM_AVM2_API_FP10_1);
    }
    if (result == FVM_OK)
    {
        /* EN: This synthetic host declares two contacts, not sensed hardware.
         * RU: Синтетический хост заявляет два контакта, а не физический датчик. */
        result = fvm_input_set_max_touch_points(context, 2);
    }
    if (result == FVM_OK)
    {
        result = fvm_input_set_multitouch_mode(context, FVM_MULTITOUCH_MODE_TOUCH_POINT);
    }
    if (result == FVM_OK)
    {
        result = fvm_input_get_max_touch_points(context, &points);
    }
    if (result == FVM_OK)
    {
        result = fvm_input_get_multitouch_mode(context, &requested);
        if (result == FVM_OK && (points != 2 || requested != FVM_MULTITOUCH_MODE_TOUCH_POINT))
        {
            result = FVM_ERROR;
        }
    }
    if (result == FVM_OK && argc == first + 1)
    {
        result = read_movie(context, argv[first]);
        if (result == FVM_OK)
        {
            result = fvm_standard_install(context);
        }
        if (result == FVM_OK)
        {
            result = fvm_swf_root(context, &root);
        }
        if (result == FVM_OK)
        {
            result = fvm_avm1_set_trace_rooted(context, trace, NULL, NULL);
        }
        if (result == FVM_OK)
        {
            result = fvm_movieclip_advance(context, root, 1);
        }
        if (result == FVM_OK)
        {
            result = contacts(context, queued);
        }
    }
    else if (result == FVM_OK)
    {
        /* EN: A context without a stage must not fabricate a touch target.
         * RU: Контекст без сцены не должен создавать фиктивную цель касания. */
        result = contacts(context, queued) == FVM_NOT_FOUND ? FVM_OK : FVM_ERROR;
    }
    printf("Touch input: %d\n", (int)result);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    return result == FVM_OK ? EXIT_SUCCESS : EXIT_FAILURE;
}
