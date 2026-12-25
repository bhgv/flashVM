/* Copyright (c) 2026 bhgv
 * EN: Verify worker cancellation at local channel waits on native threads.
 * RU: Проверить отмену worker в ожидании локального канала в нативных потоках.
 */
#include "flashvm/worker.h"
#include "flashvm/channel.h"
#include "flashvm/extensions.h"
#include "flashvm/exception.h"
#include "../ports/thread_port.h"
#include <stdio.h>


/* EN: Host-owned channel and direction, immutable until the worker joins.
 * RU: Канал и направление принадлежат хосту и неизменны до join. */
typedef struct Wait
{
    FVM_Channel *channel; /* Borrowed from host. */
    int sending;         /* Nonzero for backpressure, zero for empty receive. */
} Wait;


/* EN: Call the script-facing channel API from the worker context and confirm
 * cancellation is reported, not successful delivery. State remains host-owned.
 * RU: Вызвать API канала из контекста worker и проверить отмену, а не успешную
 * передачу. Состояние остаётся у хоста. */
static FVM_Result wait_callback(FVM_Context *context, const FVM_Value *input,
                                FVM_Value *output, void *state)
{
    Wait *wait = (Wait *)state;
    FVM_Object *object = 0;
    FVM_Worker *self = 0;
    FVM_Value ignored;
    FVM_ExceptionInfo fault;
    int stopped = 0;
    FVM_Result status = fvm_extensions_wrap_channel(context, wait->channel, &object);
    if (status != FVM_OK)
    {
        fprintf(stderr, "wrap returned %d (sending %d)\n", status, wait->sending);
        return status;
    }
    status = fvm_object_call(context, object, wait->sending ? "send" : "recv",
                             wait->sending ? 1U : 0U, wait->sending ? input : 0, &ignored);
    if (status != FVM_EXCEPTION || fvm_exception_info(context, &fault) != FVM_OK ||
        fault.code != FVM_RESOURCE_CANCELLED || fvm_exception_clear(context) != FVM_OK ||
        fvm_worker_current(context, &self) != FVM_OK ||
        fvm_worker_stop_requested(self, &stopped) != FVM_OK || !stopped)
    {
        fprintf(stderr, "call returned %d, stopped %d (sending %d)\n", status, stopped, wait->sending);
        return FVM_ERROR;
    }
    fvm_value_number(output, 1.0);
    return FVM_OK;
}


/* EN: Observe a registered wait, without assuming worker scheduling speed.
 * Return zero after a bounded poll; caller still cancels and joins.
 * RU: Наблюдать зарегистрированное ожидание независимо от скорости запуска.
 * Вернуть ноль по истечении лимита; вызывающий всё равно отменяет и делает join. */
static int waiting(const Wait *wait)
{
    unsigned int attempt;
    unsigned int direction = wait->sending ? FVM_CHANNEL_WAIT_SEND : FVM_CHANNEL_WAIT_RECV;
    for (attempt = 0; attempt < 3000U; ++attempt)
    {
        FVM_ChannelWaitState state;
        if (fvm_channel_wait_state(wait->channel, &state) != FVM_OK)
        {
            return 0;
        }
        if (state.directions & direction)
        {
            return 1;
        }
        fvm_port_thread_sleep_us(1000);
    }
    return 0;
}


/* EN: Stop one pending or not-yet-started worker, join and verify the queue,
 * then release both resources. No channel close is used to wake the worker.
 * RU: Отменить ожидающий или ещё не запущенный worker, сделать join и проверить
 * очередь, затем освободить ресурсы. Закрытие канала не используется для пробуждения. */
static int exercise(const FVM_Config *config, int sending, int early)
{
    Wait wait;
    FVM_Value input, output;
    FVM_Worker *worker = 0;
    FVM_ChannelWaitState state;
    int ok = 0, stopped = 0;
    wait.channel = 0;
    wait.sending = sending;
    fvm_value_number(&input, 73.0);
    if (fvm_channel_create(&wait.channel) != FVM_OK)
    {
        return 0;
    }
    if (!sending || (fvm_channel_set_capacity(wait.channel, 1) == FVM_OK &&
                     fvm_channel_send(wait.channel, &input) == FVM_OK))
    {
        if ((early ? fvm_worker_run_suspended(config, wait_callback, &input, &wait, &worker) :
                     fvm_worker_run(config, wait_callback, &input, &wait, &worker)) == FVM_OK)
        {
            FVM_Result first, second, joined;
            fvm_value_undefined(&output);
            ok = early || waiting(&wait);
            first = fvm_worker_stop(worker);
            second = fvm_worker_stop(worker);
            joined = fvm_worker_join(worker, &output);
            if (first != FVM_OK || second != FVM_OK || joined != FVM_OK ||
                output.type != FVM_VALUE_NUMBER || output.number != 1.0 ||
                fvm_worker_stop_requested(worker, &stopped) != FVM_OK || !stopped)
            {
                fprintf(stderr, "stop/join: %d %d %d, output %d, stopped %d\n",
                        first, second, joined, output.type, stopped);
                ok = 0;
            }
        }
        if (ok && (fvm_channel_wait_state(wait.channel, &state) != FVM_OK ||
                   state.directions || state.pending != (sending ? 1U : 0U)))
        {
            ok = 0;
        }
    }
    if (worker)
    {
        fvm_worker_destroy(worker);
    }
    fvm_channel_destroy(wait.channel);
    if (!ok)
    {
        fprintf(stderr, "failed: sending %d early %d\n", sending, early);
    }
    return ok;
}


/* EN: Exercise both wait directions and pre-start/repeated cancellation.
 * RU: Проверить оба направления ожидания, отмену до запуска и её повтор. */
int main(void)
{
    FVM_Config config;
    unsigned int i;
    if (fvm_config_init(&config) != FVM_OK)
    {
        return 1;
    }
    for (i = 0; i < 16U; ++i)
    {
        if (!exercise(&config, 0, 0) || !exercise(&config, 1, 0) ||
            !exercise(&config, 0, 1) || !exercise(&config, 1, 1))
        {
            fprintf(stderr, "Worker channel cancellation failed in round %u\n", i);
            return 1;
        }
    }
    puts("PASS 64 worker cancellations, send and recv, waiting and before start");
    return 0;
}
