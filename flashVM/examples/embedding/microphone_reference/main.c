/* Copyright (c) 2026 bhgv
 * EN: Embed the optional owner microphone reference without opening a device.
 * RU: Передать необязательный опорный сигнал микрофона без открытия устройства.
 */
#include "flashvm/avm1_microphone.h" /* Public capture API / Публичный API захвата. */
#include "flashvm/standard.h"       /* Install Microphone / Установить Microphone. */
#include "flashvm/property.h"       /* Call script API / Вызвать API скрипта. */
#include <stdio.h>                  /* Results / Результаты. */
#include <stdlib.h>                 /* Exit codes / Коды выхода. */
#include <string.h>                 /* Initialize frame / Инициализировать кадр. */

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "microphone reference line %d\n", __LINE__); \
    result = EXIT_FAILURE; goto cleanup; } } while (0) /* Retain cleanup / Очистка при отказе. */


/* EN: Show explicit grant and optional reference, without a publisher or live speaker.
 * RU: Показать явное разрешение и необязательную опору без публикации или динамика. */
int main(void)
{
    FVM_Config config;                       /* VM configuration / Параметры VM. */
    FVM_Runtime *runtime = 0;                /* Owned runtime / Владение runtime. */
    FVM_Context *context = 0;                /* Owned context / Владение контекстом. */
    FVM_Value klass, mic, arg, out;           /* Borrowed script values / Значения скрипта. */
    FVM_MediaFrame frame;                    /* Borrowed PCM descriptor / Описатель PCM. */
    const short pcm[64] = {0};                /* Synthetic capture / Синтетический захват. */
    const short played[32] = {0};             /* Synthetic playback reference / Синтетическая опора. */
    int requested = -1;                      /* Copy into host storage / Копия в память хоста. */
    int result = EXIT_SUCCESS;               /* Final status / Итог. */

    CHECK(fvm_config_init(&config) == FVM_OK);                /* Defaults / По умолчанию. */
    CHECK(fvm_runtime_create(&config, &runtime) == FVM_OK);    /* Create runtime / Создать runtime. */
    CHECK(fvm_context_create(runtime, &context) == FVM_OK);    /* Create VM / Создать VM. */
    CHECK(fvm_standard_install(context) == FVM_OK);           /* Install services / Установить сервисы. */
    CHECK(fvm_avm1_microphone_echo_requested(context, &requested) == FVM_NOT_FOUND); /* No grant / Нет разрешения. */
    CHECK(fvm_avm1_set_microphone_source(context, "Synthetic PCM") == FVM_OK);       /* Explicit grant / Разрешение. */
    CHECK(fvm_get_global(context, "Microphone", &klass) == FVM_OK && klass.type == FVM_VALUE_OBJECT); /* Class / Класс. */
    CHECK(fvm_object_call(context, klass.object, "get", 0, 0, &mic) == FVM_OK && mic.type == FVM_VALUE_OBJECT); /* Receiver / Объект. */
    fvm_value_boolean(&arg, 1);                                                 /* Script preference / Запрос скрипта. */
    CHECK(fvm_object_call(context, mic.object, "setUseEchoSuppression", 1, &arg, &out) == FVM_OK); /* Request / Запрос. */
    CHECK(fvm_avm1_microphone_echo_requested(context, &requested) == FVM_OK && requested == 1); /* Query / Прочитать. */
    memset(&frame, 0, sizeof(frame));                      /* Zero non-audio fields / Обнулить прочие поля. */
    frame.kind = FVM_MEDIA_AUDIO;                         /* Mono PCM / Моно PCM. */
    frame.data = (const unsigned char *)pcm;              /* Borrow capture / Заимствовать кадр. */
    frame.size = sizeof(pcm);                             /* Byte length / Размер в байтах. */
    frame.samples = sizeof(pcm) / sizeof(pcm[0]);          /* Sample count / Число отсчётов. */
    frame.channels = 1;                                  /* Mono capture / Моно захват. */
    frame.sample_rate = FVM_AVM1_MICROPHONE_DEFAULT_HZ;    /* Default capture rate / Частота захвата. */
    CHECK(fvm_avm1_microphone_frame_with_reference(context, &frame, played, sizeof(played) / sizeof(played[0])) == FVM_OK); /* Accepted / Принят. */
    CHECK(fvm_avm1_microphone_frame_with_reference(context, &frame, 0, 1) == FVM_INVALID_ARGUMENT); /* Reject / Отклонить. */
    CHECK(fvm_avm1_microphone_frame_with_reference(context, 0, 0, 0) == FVM_OK); /* Mute / Выключить вывод. */
    CHECK(fvm_avm1_set_microphone_source(context, 0) == FVM_OK);                 /* Revoke / Отозвать. */
    CHECK(fvm_avm1_microphone_echo_requested(context, &requested) == FVM_NOT_FOUND && requested == 1); /* Preserve output / Не менять. */
    puts("PASS C90 microphone reference grant, preference and validation");     /* Report / Итог. */
cleanup:                                                                      /* Common cleanup / Очистка. */
    if (context)                                                               /* Only created context / Если создан. */
    {
        fvm_context_destroy(context);                                         /* Release context / Освободить. */
    }
    if (runtime)                                                               /* Only created runtime / Если создан. */
    {
        fvm_runtime_destroy(runtime);                                         /* Release runtime / Освободить. */
    }
    return result;                                                             /* Exit status / Итог. */
}
