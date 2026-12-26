/* Copyright (c) 2026 bhgv
 * [GC:] EN: Stop the context's registered native audio outputs and fence queued
 * dynamic producers. Independent contexts and standalone outputs are unaffected.
 * RU: Остановить зарегистрированные звуковые выходы контекста и отменить
 * ожидающих динамических производителей. Независимые контексты не изменяются.
 */
#include "channel.hpp"
#include "../../standard/linked_sound_completion.hpp"


/* [GC:] EN: Stop every admitted active output and registered stop binding in
 * context; preserve the first failure and leave failed outputs active for retry.
 * No registry mutation or nested stop in a native audio callback. The caller
 * is the VM owner; pending dynamic callbacks are fenced before native stops.
 * RU: Остановить все допущенные активные выходы и регистрации stop контекста;
 * сохранить первый сбой, оставив неостановленные выходы активными для повтора.
 * Без изменения реестра и повторного входа из callback. Вызывает владелец VM;
 * ожидающие динамические callback отменяются до нативных остановок. */
FVM_Result fvm_audio_stop_all(FVM_Context *context)
{
    if (!fvm_audio_context_valid(context))
    {
        return FVM_INVALID_ARGUMENT;
    }

    fvm_linked_sound_cancel_producers(context);
    FVM_Result first = FVM_OK;
    FVM_AudioCallbackGuard guard(context);
    for (size_t i = 0; i < context->audio_channels.size(); ++i)
    {
        FVM_AudioChannel *channel = context->audio_channels[i];
        if (!channel->active)
        {
            continue;
        }
        const FVM_Result result = fvm_audio_invoke_stop(channel->output.stop, channel->output.userdata);
        if (result == FVM_OK)
        {
            channel->active = false;
        }
        else if (first == FVM_OK)
        {
            first = result;
        }
    }
    for (size_t i = 0; i < context->audio_stop_bindings.size(); ++i)
    {
        FVM_AudioStopBinding *binding = context->audio_stop_bindings[i];
        const FVM_Result result = fvm_audio_invoke_stop(binding->stop, binding->userdata);
        if (first == FVM_OK && result != FVM_OK)
        {
            first = result;
        }
    }
    return first;
}
