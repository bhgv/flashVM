/* Copyright (c) 2026 bhgv
 * EN: Drive recognized gesture records from a portable C90 host.
 * RU: Доставить распознанные жесты из переносимого хоста C90.
 */
#include "flashvm/gesture_event.h"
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


/* EN: Six normalized samples for the AS3 tutorial; no device recognizer.
 * RU: Шесть нормализованных отсчётов для урока AS3; без распознавателя устройств. */
static FVM_Result gestures(FVM_Context *context, int queued)
{
    static const FVM_GestureEventKind kinds[] = {
        FVM_GESTURE_EVENT_PAN, FVM_GESTURE_EVENT_ROTATE, FVM_GESTURE_EVENT_ZOOM,
        FVM_GESTURE_EVENT_SWIPE, FVM_GESTURE_EVENT_TWO_FINGER_TAP, FVM_GESTURE_EVENT_PRESS_AND_TAP
    };
    static const FVM_GestureEventPhase phases[] = {
        FVM_GESTURE_EVENT_PHASE_BEGIN, FVM_GESTURE_EVENT_PHASE_UPDATE, FVM_GESTURE_EVENT_PHASE_UPDATE,
        FVM_GESTURE_EVENT_PHASE_ALL, FVM_GESTURE_EVENT_PHASE_ALL, FVM_GESTURE_EVENT_PHASE_ALL
    };
    FVM_GestureEventSample event;
    FVM_Result result = FVM_OK;
    unsigned int i, processed = 0;
    memset(&event, 0, sizeof(event));
    event.struct_size = (unsigned long)sizeof(event);
    event.stage_x = 30;
    event.stage_y = 40;
    event.tap_stage_x = 36;
    event.tap_stage_y = 44;
    event.scale_x = 2;
    event.scale_y = 3;
    event.rotation = 45;
    for (i = 0; result == FVM_OK && i < sizeof(kinds) / sizeof(*kinds); ++i)
    {
        event.kind = kinds[i];
        event.phase = phases[i];
        event.offset_x = i == 3 ? 1 : 3;
        event.offset_y = i == 3 ? -1 : -2;
        result = queued ? fvm_input_enqueue_gesture_event(context, &event) :
            fvm_input_dispatch_gesture_event(context, &event);
    }
    if (result == FVM_OK && queued)
    {
        result = fvm_input_pump(context, 0, &processed);
        if (result == FVM_OK && processed != sizeof(kinds) / sizeof(*kinds))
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
    unsigned long mask = 0;
    const unsigned long declared = FVM_GESTURE_EVENT_PAN | FVM_GESTURE_EVENT_ZOOM | FVM_GESTURE_EVENT_PRESS_AND_TAP;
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
        /* EN: Declare backend support, not sensed hardware.
         * RU: Заявить поддержку backend, а не физически опрошенное оборудование. */
        result = fvm_input_set_gesture_event_mask(context, declared);
    }
    if (result == FVM_OK)
    {
        result = fvm_input_get_gesture_event_mask(context, &mask);
        if (result == FVM_OK && mask != declared)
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
            result = gestures(context, queued);
        }
    }
    else if (result == FVM_OK)
    {
        /* EN: A context without a stage must not fabricate a gesture target.
         * RU: Контекст без сцены не должен создавать фиктивную цель жеста. */
        result = gestures(context, queued) == FVM_NOT_FOUND ? FVM_OK : FVM_ERROR;
    }
    printf("Gesture input: %d\n", (int)result);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    return result == FVM_OK ? EXIT_SUCCESS : EXIT_FAILURE;
}
