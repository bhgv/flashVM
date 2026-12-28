/* Copyright (c) 2026 bhgv
 * EN: Copy original ATF data into a background job, then publish on owner.
 * RU: Скопировать оригинальный ATF в фоновый запрос, опубликовать владельцем.
 */
#include "flashvm/graphics_atf_queue.h" /* Worker API / API рабочего потока. */
#include "thread_port.h" /* CLI-only sleep adapter / Пауза консольного примера. */
#include <stdio.h> /* Pixel diagnostic / Диагностика пикселей. */
#include <string.h> /* Discard input after submit / Удалить вход после submit. */

#define WAIT_ATTEMPTS 5000U /* At most 5000 polls / До 5000 опросов. */
#define WAIT_US 1000UL /* CLI yield; graphical host uses its loop / Пауза CLI, GUI использует цикл. */


/* EN: Submit one 2x2 original BC1 asset and take its result on owner.
 * No parameters; return nonzero on any failure, clean every owned resource.
 * RU: Отправить оригинальный BC1 2x2 и принять результат владельцем.
 * Без параметров; ненулевой выход при любой ошибке, очистить все ресурсы. */
int main(void)
{
    unsigned char asset[] = { /* Mutable caller storage / Изменяемый вход. */
        'A','T','F',0,0,21,3,1,1,1, /* Legacy ATF header, 2x2 / Заголовок 2x2. */
        0,0,8,0,248,0,0,0,0,0,0, /* Red BC1 block / Красный блок BC1. */
        0,0,0,0,0,0 /* Absent PVRTC and ETC1 / Нет PVRTC и ETC1. */
    };
    FVM_GraphicsAtfQueue *queue = NULL; /* Worker owner / Владелец потока. */
    FVM_GraphicsAtfCompletion completed; /* One transferred result / Переданный результат. */
    FVM_GraphicsDeviceConfig config; /* CPU device configuration / Параметры CPU. */
    FVM_GraphicsDevice *device = NULL; /* Device owner / Владелец устройства. */
    FVM_GraphicsHandle texture; /* Device-local texture / Токен текстуры. */
    FVM_Result status = FVM_NOT_FOUND; /* No completion yet / Результата пока нет. */
    unsigned long ticket; /* Per-queue job identity / ID запроса. */
    unsigned char rgba[16]; /* Four straight RGBA pixels / Четыре прямых RGBA. */
    unsigned int i; /* Poll/pixel loop counter / Счётчик опроса/пикселей. */
    int result = 1; /* Nonzero until pixels verified / Ошибка до проверки. */
    memset(&completed,0,sizeof(completed)); /* Ensure cleanup safe / Безопасная очистка. */
    completed.struct_size = sizeof(completed); /* ABI contract / Договор ABI. */
    if (fvm_graphics_atf_queue_create(1,sizeof(asset)+sizeof(rgba),&queue) != FVM_OK || /* Exact budget / Точный лимит. */
        fvm_graphics_atf_queue_submit(queue,asset,sizeof(asset),&ticket) != FVM_OK) /* Copy then enqueue / Копия и очередь. */
    { /* Refused admission / Отказ допуска. */
        goto cleanup; /* All ownership converges below / Общая очистка. */
    }
    memset(asset,0,sizeof(asset)); /* Worker has its own bytes / Поток имеет копию. */
    for (i = 0; i < WAIT_ATTEMPTS; ++i) /* The CLI waits cooperatively / CLI опрашивает. */
    { /* One owner tick / Один шаг владельца. */
        status = fvm_graphics_atf_queue_poll(queue,&completed); /* Never waits for codec / Не ждёт кодек. */
        if (status != FVM_NOT_FOUND) /* Ready or error / Готово или ошибка. */
        {
            break; /* Inspect below / Проверить ниже. */
        }
        fvm_port_thread_sleep_us(WAIT_US); /* Yield; GUI would process input / Пауза; GUI обработал бы ввод. */
    }
    if (status != FVM_OK || completed.result != FVM_OK || completed.ticket != ticket) /* Validate correlation / Проверить ID. */
    {
        goto cleanup; /* Timeout/error / Таймаут или отказ. */
    }
    fvm_graphics_atf_queue_destroy(queue); /* Join; image remains owned here / Join; изображение остаётся. */
    queue = NULL; /* No second destruction / Не удалять дважды. */
    if (fvm_graphics_device_config_init(&config) != FVM_OK || /* Defaults / По умолчанию. */
        fvm_graphics_device_create_cpu(&config,&device) != FVM_OK || /* Reference CPU / Эталон CPU. */
        fvm_graphics_texture_create(device,2,2,1,1,&texture) != FVM_OK || /* Exact mip chain / Точная цепочка mip. */
        fvm_graphics_texture_upload_atf_image(device,texture,completed.image,0) != FVM_OK || /* Owner publication / Публикация. */
        fvm_graphics_texture_read(device,texture,0,0,rgba,sizeof(rgba)) != FVM_OK) /* Read every pixel / Прочитать пиксели. */
    {
        goto cleanup; /* Device failure / Ошибка устройства. */
    }
    for (i = 0; i < sizeof(rgba); i += 4U) /* Verify full texture / Проверить текстуру. */
    {
        if (rgba[i] != 255 || rgba[i+1U] || rgba[i+2U] || rgba[i+3U] != 255) /* Red / Красный. */
        {
            goto cleanup; /* Unexpected pixel / Неверный пиксель. */
        }
    }
    puts("ATF queue: 4 pixels 255 0 0 255"); /* Expected output / Ожидаемый вывод. */
    result = 0; /* Verified / Проверено. */
cleanup: /* Common release path / Общая очистка. */
    fvm_graphics_atf_queue_destroy(queue); /* Cancels pending jobs and joins / Отмена и join. */
    fvm_graphics_device_destroy(device); /* Includes texture / Вместе с текстурой. */
    fvm_graphics_atf_image_destroy(completed.image); /* Independent transferred result / Независимый результат. */
    return result; /* Host exit code / Код выхода. */
}
