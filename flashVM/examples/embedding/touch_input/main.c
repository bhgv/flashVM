/* Copyright (c) 2026 bhgv
 * EN: Drive two explicit contacts from a portable C90 host.
 * RU: Доставить два явных касания из переносимого хоста C90.
 */
#include "flashvm/touch.h"
#include "flashvm/avm2_api_profile.h"
#include "flashvm/avm1.h"
#include "flashvm/movieclip.h"
#include "flashvm/standard.h"
#include "flashvm/swf.h"
#include <stdio.h>
#include <stdlib.h>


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
static FVM_Result contacts(FVM_Context *context)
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

    result = fvm_input_dispatch_touch(context, FVM_TOUCH_BEGIN, &a);
    if (result == FVM_OK)
    {
        result = fvm_input_dispatch_touch(context, FVM_TOUCH_BEGIN, &b);
    }
    if (result == FVM_OK)
    {
        a.stage_x += 2;
        a.stage_y += 4;
        result = fvm_input_dispatch_touch(context, FVM_TOUCH_MOVE, &a);
    }
    if (result == FVM_OK)
    {
        result = fvm_input_dispatch_touch(context, FVM_TOUCH_END, &b);
    }
    if (result == FVM_OK)
    {
        result = fvm_input_dispatch_touch(context, FVM_TOUCH_END, &a);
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

    if (argc != 1 && argc != 2)
    {
        fprintf(stderr, "usage: %s [movie.swf]\n", argv[0]);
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
    if (result == FVM_OK && argc == 2)
    {
        result = read_movie(context, argv[1]);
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
            result = contacts(context);
        }
    }
    else if (result == FVM_OK)
    {
        /* EN: A context without a stage must not fabricate a touch target.
         * RU: Контекст без сцены не должен создавать фиктивную цель касания. */
        result = contacts(context) == FVM_NOT_FOUND ? FVM_OK : FVM_ERROR;
    }
    printf("Touch input: %d\n", (int)result);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    return result == FVM_OK ? EXIT_SUCCESS : EXIT_FAILURE;
}
