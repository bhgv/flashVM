/* Copyright (c) 2026 bhgv
 * EN: Real portable worker queue, bounded admission, results and cancellation.
 * RU: Реальная переносимая очередь, лимиты, результаты и отмена.
 */
#include "flashvm/graphics_atf_queue.h"
#include "thread_port.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"ATF queue:%d: %s\n",__LINE__,#x); goto cleanup; } } while (0)
#define POLL_ATTEMPTS 5000U /* Bounded wait for test / Предел ожидания теста. */
#define POLL_SLEEP_US 1000UL /* Yield between polls / Пауза между опросами. */
#define PREFIX_BYTES 27U /* Exact small ATF fixture / Точный малый ATF. */
#define RGBA_BYTES 16U /* 2x2 RGBA / 2x2 RGBA. */
#define RESERVE_BYTES (PREFIX_BYTES + RGBA_BYTES) /* Exact reservation / Точный резерв. */
#define BATCH_JOBS 8U /* Independent requests per stress batch / Запросов в пакете. */
#define STRESS_BATCHES 32U /* Repeated submit/cancel/drain / Циклы. */

/* EN: Original 2x2 legacy red BC1 prefix plus ignored bytes.
 * RU: Оригинальный красный BC1 2x2 и игнорируемый хвост. */
static const unsigned char red[] = {
    'A','T','F',0,0,21,3,1,1,1,
    0,0,8,0,248,0,0,0,0,0,0, 0,0,0, 0,0,0,
    0x7f,0x55
};

/* EN: Framing-valid ETC1 with invalid red differential 0 + (-4).
 * RU: Корректная разметка ETC1 с неверным красным 0 + (-4). */
static const unsigned char broken_etc[] = {
    'A','T','F',0,0,21,3,1,1,1,
    0,0,0, 0,0,0, 0,0,8,4,0,0,2,0,0,0,0
};


/* EN: Poll a queue with a bounded test timeout; return first non-NOT_FOUND.
 * RU: Опросить очередь с пределом ожидания; первый не-NOT_FOUND. */
static FVM_Result wait_result(FVM_GraphicsAtfQueue *queue, FVM_GraphicsAtfCompletion *out)
{
    unsigned int i;
    for (i = 0; i < POLL_ATTEMPTS; ++i)
    {
        FVM_Result result = fvm_graphics_atf_queue_poll(queue, out);
        if (result != FVM_NOT_FOUND)
        {
            return result;
        }
        fvm_port_thread_sleep_us(POLL_SLEEP_US);
    }
    return FVM_NOT_FOUND;
}


/* EN: Owner publishes a detached 2x2 result and compares every channel.
 * RU: Владелец публикует независимый результат 2x2 и проверяет каждый канал. */
static int pixels(FVM_GraphicsAtfImage *image, unsigned int r, unsigned int g,
    unsigned int b)
{
    FVM_GraphicsAtfInfo info;
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle texture;
    unsigned char rgba[RGBA_BYTES];
    size_t i;
    int ok = 0;
    info.struct_size = sizeof(info);
    CHECK(fvm_graphics_atf_image_info(image,&info) == FVM_OK);
    CHECK(info.encoded_bytes == PREFIX_BYTES && info.rgba_bytes == RGBA_BYTES);
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&device) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device,2,2,1,1,&texture) == FVM_OK);
    CHECK(fvm_graphics_texture_upload_atf_image(device,texture,image,0) == FVM_OK);
    CHECK(fvm_graphics_texture_read(device,texture,0,0,rgba,sizeof(rgba)) == FVM_OK);
    for (i = 0; i < sizeof(rgba); i += 4U)
    {
        CHECK(rgba[i] == r && rgba[i+1U] == g && rgba[i+2U] == b && rgba[i+3U] == 255);
    }
    ok = 1;
cleanup:
    fvm_graphics_device_destroy(device);
    return ok;
}


/* EN: FIFO correlated completions, exact caps, source snapshot, worker
 * failure after framing and transfer after queue destruction.
 * RU: FIFO и ID результатов, точные лимиты, копия входа, отказ после
 * проверки разметки и передача до уничтожения очереди. */
static int admission(void)
{
    FVM_GraphicsAtfQueue *queue = NULL;
    FVM_GraphicsAtfQueue *other = NULL;
    FVM_GraphicsAtfCompletion done;
    FVM_GraphicsAtfImage *retained = NULL;
    FVM_GraphicsAtfInfo info;
    unsigned char input[sizeof(red)];
    unsigned long first, second, third, ticket;
    int ok = 0;
    memset(&done,0,sizeof(done));
    done.struct_size = sizeof(done);
    done.ticket = 55;
    done.result = FVM_ERROR;
    CHECK(fvm_graphics_atf_queue_create(0,RESERVE_BYTES,&queue) == FVM_INVALID_ARGUMENT && !queue);
    CHECK(fvm_graphics_atf_queue_create(FVM_GRAPHICS_ATF_QUEUE_MAX_JOBS+1U,RESERVE_BYTES,&queue) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_atf_queue_create(1,0,&queue) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_atf_queue_create(1,RESERVE_BYTES-1U,&other) == FVM_OK);
    ticket = 77;
    CHECK(fvm_graphics_atf_queue_submit(other,red,sizeof(red),&ticket) == FVM_OUT_OF_MEMORY && ticket == 77);
    fvm_graphics_atf_queue_destroy(other);
    other = NULL;
    CHECK(fvm_graphics_atf_queue_create(2,2U*RESERVE_BYTES,&queue) == FVM_OK);
    CHECK(fvm_graphics_atf_queue_poll(queue,&done) == FVM_NOT_FOUND && done.ticket == 55 && done.result == FVM_ERROR);
    CHECK(fvm_graphics_atf_queue_cancel(queue,0) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_atf_queue_cancel(queue,77) == FVM_NOT_FOUND);
    CHECK(fvm_graphics_atf_queue_submit(queue,red,PREFIX_BYTES-1U,&ticket) == FVM_INVALID_ARGUMENT && ticket == 77);
    memcpy(input,red,sizeof(input));
    CHECK(fvm_graphics_atf_queue_submit(queue,input,sizeof(input),&first) == FVM_OK && first != 0);
    memset(input,0,sizeof(input));
    info.struct_size = sizeof(info);
    CHECK(fvm_graphics_atf_probe(broken_etc,sizeof(broken_etc),&info) == FVM_OK);
    CHECK(fvm_graphics_atf_queue_submit(queue,broken_etc,sizeof(broken_etc),&second) == FVM_OK && second > first);
    CHECK(fvm_graphics_atf_queue_submit(queue,red,sizeof(red),&ticket) == FVM_OUT_OF_MEMORY && ticket == 77);
    CHECK(wait_result(queue,&done) == FVM_OK && done.ticket == first && done.result == FVM_OK && done.image);
    retained = done.image;
    done.image = NULL;
    CHECK(fvm_graphics_atf_queue_cancel(queue,first) == FVM_NOT_FOUND);
    CHECK(pixels(retained,255,0,0));
    memcpy(input,red,sizeof(input));
    input[13] = 224;
    input[14] = 7; /* Green BC1 565 / Зелёный BC1 565. */
    CHECK(fvm_graphics_atf_queue_submit(queue,input,sizeof(input),&third) == FVM_OK && third > second);
    memset(input,0,sizeof(input));
    CHECK(wait_result(queue,&done) == FVM_OK && done.ticket == second &&
        done.result == FVM_INVALID_ARGUMENT && !done.image);
    CHECK(wait_result(queue,&done) == FVM_OK && done.ticket == third && done.result == FVM_OK && done.image);
    CHECK(pixels(done.image,0,255,0));
    CHECK(fvm_graphics_atf_queue_poll(queue,&done) == FVM_NOT_FOUND && done.ticket == third && done.image);
    fvm_graphics_atf_queue_destroy(queue);
    queue = NULL;
    CHECK(pixels(retained,255,0,0) && pixels(done.image,0,255,0));
    ok = 1;
cleanup:
    fvm_graphics_atf_queue_destroy(other);
    fvm_graphics_atf_queue_destroy(queue);
    fvm_graphics_atf_image_destroy(retained);
    fvm_graphics_atf_image_destroy(done.image);
    return ok;
}


/* EN: Distinguish job cap from payload cap; two workers, many immediate and
 * delayed cancellations. Completed survivors keep FIFO; cancellation may
 * happen before, during or after decode depending on scheduling.
 * RU: Раздельные лимиты записей/байтов; два потока, немедленные и отложенные
 * отмены. Неотменённые результаты FIFO; фаза отмены зависит от планировщика. */
static int cancellation(void)
{
    FVM_GraphicsAtfQueue *queue = NULL, *other = NULL;
    FVM_GraphicsAtfCompletion done;
    unsigned long tickets[BATCH_JOBS], outside, previous = 0, sentinel = 99;
    unsigned int batch, i;
    int ok = 0;
    memset(&done,0,sizeof(done));
    done.struct_size = sizeof(done);
    CHECK(fvm_graphics_atf_queue_create(BATCH_JOBS,(BATCH_JOBS+1U)*RESERVE_BYTES,&queue) == FVM_OK);
    CHECK(fvm_graphics_atf_queue_create(2,RESERVE_BYTES,&other) == FVM_OK);
    CHECK(fvm_graphics_atf_queue_submit(other,red,sizeof(red),&outside) == FVM_OK);
    CHECK(fvm_graphics_atf_queue_submit(other,red,sizeof(red),&sentinel) == FVM_OUT_OF_MEMORY && sentinel == 99);
    for (batch = 0; batch < STRESS_BATCHES; ++batch)
    {
        for (i = 0; i < BATCH_JOBS; ++i)
        {
            CHECK(fvm_graphics_atf_queue_submit(queue,red,sizeof(red),&tickets[i]) == FVM_OK);
            CHECK(tickets[i] > previous);
            previous = tickets[i];
        }
        CHECK(fvm_graphics_atf_queue_submit(queue,red,sizeof(red),&sentinel) == FVM_OUT_OF_MEMORY && sentinel == 99);
        if (batch % 2U)
        {
            fvm_port_thread_sleep_us(POLL_SLEEP_US);
        }
        for (i = 0; i < BATCH_JOBS; i += 2U)
        {
            CHECK(fvm_graphics_atf_queue_cancel(queue,tickets[i]) == FVM_OK);
            CHECK(fvm_graphics_atf_queue_cancel(queue,tickets[i]) == FVM_NOT_FOUND);
        }
        for (i = 1; i < BATCH_JOBS; i += 2U)
        {
            CHECK(wait_result(queue,&done) == FVM_OK && done.ticket == tickets[i] && done.result == FVM_OK && done.image);
            fvm_graphics_atf_image_destroy(done.image);
            done.image = NULL;
        }
        CHECK(fvm_graphics_atf_queue_poll(queue,&done) == FVM_NOT_FOUND);
    }
    CHECK(wait_result(other,&done) == FVM_OK && done.ticket == outside && done.result == FVM_OK && done.image);
    fvm_graphics_atf_image_destroy(done.image);
    done.image = NULL;
    CHECK(fvm_graphics_atf_queue_submit(other,red,sizeof(red),&outside) == FVM_OK);
    /* Leave live or ready work to destroy / Оставить живую или готовую работу для destroy. */
    CHECK(fvm_graphics_atf_queue_submit(queue,red,sizeof(red),&tickets[0]) == FVM_OK);
    CHECK(fvm_graphics_atf_queue_submit(queue,red,sizeof(red),&tickets[1]) == FVM_OK);
    ok = 1;
cleanup:
    fvm_graphics_atf_queue_destroy(queue);
    fvm_graphics_atf_queue_destroy(other);
    fvm_graphics_atf_image_destroy(done.image);
    return ok;
}


/* EN: Run both independent groups; nonzero exit on failure.
 * RU: Обе независимые группы; ненулевой выход при ошибке. */
int main(void)
{
    if (!admission() || !cancellation())
    {
        return EXIT_FAILURE;
    }
    puts("ATF queue: snapshot, FIFO, exact limits, worker errors, cancel, reuse, join PASS");
    return EXIT_SUCCESS;
}
