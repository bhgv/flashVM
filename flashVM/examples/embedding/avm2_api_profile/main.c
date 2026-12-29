/* Copyright (c) 2026 bhgv
 * EN: Select a native-name profile before loading a movie.
 * RU: Выбрать профиль нативных имён до загрузки фильма.
 */
#include "flashvm/avm2_api_profile.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* EN: Read a counted SWF produced from source; cap memory in this example.
 * RU: Прочитать собранный из исходников SWF; ограничить память примера. */
static FVM_Result load(FVM_Context *context, const char *path)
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


/* EN: Select an optional profile and load argv[2] under the default local policy.
 * Return failure on invalid arguments, configuration or load errors.
 * RU: Выбрать профиль и загрузить argv[2] со стандартной локальной политикой.
 * Вернуть ошибку при неверных аргументах, настройках или сбое загрузки. */
int main(int argc, char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    FVM_AVM2ApiProfile profile = FVM_AVM2_API_FP10_1;
    FVM_AVM2ApiProfile selected;
    FVM_Result result;

    if (argc != 1 && argc != 3)
    {
        fprintf(stderr, "usage: %s [auto|9|10.0|10.1|10.2|10.3|11.0|23|24 movie.swf]\n", argv[0]);
        return EXIT_FAILURE;
    }
    if (argc == 3)
    {
        if (!strcmp(argv[1], "auto"))
        {
            profile = FVM_AVM2_API_AUTO;
        }
        else if (!strcmp(argv[1], "9"))
        {
            profile = FVM_AVM2_API_FP9;
        }
        else if (!strcmp(argv[1], "10.0"))
        {
            profile = FVM_AVM2_API_FP10_0;
        }
        else if (!strcmp(argv[1], "10.2"))
        {
            profile = FVM_AVM2_API_FP10_2;
        }
        else if (!strcmp(argv[1], "10.3"))
        {
            profile = FVM_AVM2_API_FP10_3;
        }
        /* EN: Select the first FP11 profile without raising the SWF ceiling.
         * RU: Выбрать первый профиль FP11 без повышения потолка SWF. */
        else if (!strcmp(argv[1], "11.0"))
        {
            profile = FVM_AVM2_API_FP11_0;
        }
        else if (!strcmp(argv[1], "23"))
        {
            profile = FVM_AVM2_API_FP23;
        }
        else if (!strcmp(argv[1], "24")) /* FP24 visibility ceiling / Предел видимости FP24. */
        {                                /* Apply before load / Применить до загрузки. */
            profile = FVM_AVM2_API_FP24;  /* SWF35 can read spherical metadata / Данные сферы для SWF35. */
        }                                /* Preserve older ceilings / Сохранить прежние пределы. */
        else if (strcmp(argv[1], "10.1"))
        {
            return EXIT_FAILURE;
        }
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

    /* EN: Configure the opaque context; do not modify the ABI 4 config.
     * RU: Настроить непрозрачный контекст, не меняя конфигурацию ABI 4. */
    if (result == FVM_OK)
    {
        result = fvm_context_set_avm2_local_sandbox(context, FVM_AVM2_LOCAL_AUTO);
    }
    if (result == FVM_OK)
    {
        result = fvm_context_set_avm2_api_profile(context, profile);
    }
    if (result == FVM_OK)
    {
        result = fvm_context_get_avm2_api_profile(context, &selected);
        if (result == FVM_OK && selected != profile)
        {
            result = FVM_ERROR;
        }
    }
    if (result == FVM_OK && argc == 3)
    {
        result = load(context, argv[2]);
    }
    if (result == FVM_OK)
    {
        printf("Native-name profile %d selected\n", (int)selected);
    }
    else
    {
        fprintf(stderr, "Profile or load failed: %d\n", (int)result);
    }
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    return result == FVM_OK ? EXIT_SUCCESS : EXIT_FAILURE;
}
