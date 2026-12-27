/* Copyright (c) 2026 bhgv
 * EN: Exercise the enhanced capture mailbox without pretending a hardware
 * echo canceller is present. The host fixture explicitly confirms options.
 * RU: Проверить обмен enhanced capture без имитации аппаратного AEC.
 * Тестовый хост явно подтверждает применённые параметры.
 */
#include "flashvm/avm1_microphone.h"
#include "flashvm/standard.h"
#include "flashvm/gc.h"
#include "../src/core/runtime.hpp"
#include <cstdio>
#include <cstdlib>

#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr, "enhanced microphone line %d: %s\n", __LINE__, #condition); \
    std::exit(EXIT_FAILURE); } } while (0)

namespace
{

/* EN: Read only the live adapter's confirmed state. / RU: Читать подтверждённое состояние адаптера. */
FVM_MicrophoneEnhancedOptions read(FVM_Context *context, FVM_Object *microphone)
{
    FVM_MicrophoneEnhancedOptions options;
    CHECK(fvm_avm1_microphone_enhanced_init(&options) == FVM_OK);
    CHECK(fvm_avm1_microphone_enhanced_read(context, microphone, &options) == FVM_OK);
    return options;
}

}


/* EN: Cover validation, owner admission, asynchronous requests, device
 * replacement and GC; no audio backend or generated binary fixture required.
 * RU: Проверить валидацию, допуск владельца, асинхронные запросы,
 * замену устройства и GC; без аудиобэкенда и бинарной фикстуры. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0, *other = 0;
    CHECK(fvm_config_init(&config) == FVM_OK);
    CHECK(fvm_runtime_create(&config, &runtime) == FVM_OK);
    CHECK(fvm_context_create(runtime, &context) == FVM_OK);
    CHECK(fvm_context_create(runtime, &other) == FVM_OK);
    CHECK(fvm_standard_install(context) == FVM_OK);
    CHECK(fvm_standard_install(other) == FVM_OK);

    FVM_MicrophoneEnhancedOptions applied, requested, output;
    CHECK(fvm_avm1_microphone_enhanced_init(&applied) == FVM_OK);
    CHECK(applied.mode == FVM_MIC_ENHANCED_FULL_DUPLEX && applied.echo_path_ms == 128 &&
        applied.non_linear_processing == 1 && applied.is_voice_detected == -1);
    output = applied;
    CHECK(fvm_avm1_microphone_enhanced_adapter(context, FVM_MIC_ENHANCED_MODE_ALL, &applied) == FVM_NOT_FOUND);
    CHECK(fvm_avm1_set_microphone_source(context, "test enhanced source") == FVM_OK);
    FVM_Object *first = context->avm1_microphone;
    CHECK(first && fvm_gc_pin(context, first) == FVM_OK);
    CHECK(fvm_avm1_microphone_enhanced_read(context, first, &output) == FVM_NOT_FOUND);
    CHECK(fvm_avm1_microphone_enhanced_request(context, first, &applied) == FVM_NOT_FOUND);
    CHECK(fvm_avm1_microphone_enhanced_adapter(context, FVM_MIC_ENHANCED_MODE_OFF, &applied) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_avm1_microphone_enhanced_adapter(context, FVM_MIC_ENHANCED_MODE_ALL | 128U, &applied) == FVM_INVALID_ARGUMENT);
    const unsigned int modes = FVM_MIC_ENHANCED_MODE_OFF | FVM_MIC_ENHANCED_MODE_FULL_DUPLEX |
        FVM_MIC_ENHANCED_MODE_HEADSET;
    CHECK(fvm_avm1_microphone_enhanced_adapter(context, modes, &applied) == FVM_OK);
    CHECK(read(context, first).mode == FVM_MIC_ENHANCED_FULL_DUPLEX);
    CHECK(fvm_avm1_microphone_enhanced_read(other, first, &output) == FVM_NOT_FOUND);
    unsigned long ticket = 456;
    CHECK(fvm_avm1_microphone_enhanced_take(context, &ticket, &output) == FVM_NOT_FOUND && ticket == 456);
    requested = applied;
    requested.mode = FVM_MIC_ENHANCED_HALF_DUPLEX;
    CHECK(fvm_avm1_microphone_enhanced_request(context, first, &requested) == FVM_INVALID_ARGUMENT);
    requested.mode = FVM_MIC_ENHANCED_HEADSET;
    requested.echo_path_ms = 129;
    CHECK(fvm_avm1_microphone_enhanced_request(context, first, &requested) == FVM_INVALID_ARGUMENT);
    requested.echo_path_ms = 256;
    CHECK(fvm_avm1_microphone_enhanced_request(context, first, &requested) == FVM_OK);
    CHECK(read(context, first).echo_path_ms == 128);
    CHECK(fvm_avm1_microphone_enhanced_complete(context, context->microphone_enhanced_sequence, &requested) == FVM_NOT_FOUND);
    CHECK(fvm_avm1_microphone_enhanced_take(context, &ticket, &output) == FVM_OK &&
        output.mode == FVM_MIC_ENHANCED_HEADSET && output.echo_path_ms == 256);
    const unsigned long first_ticket = ticket;
    CHECK(fvm_avm1_microphone_enhanced_take(context, &ticket, &output) == FVM_NOT_FOUND && ticket == first_ticket);
    CHECK(fvm_avm1_microphone_enhanced_request(context, first, &requested) == FVM_OK);
    CHECK(fvm_avm1_microphone_enhanced_take(context, &ticket, &output) == FVM_NOT_FOUND);

    requested.mode = FVM_MIC_ENHANCED_OFF;
    CHECK(fvm_avm1_microphone_enhanced_request(context, first, &requested) == FVM_OK);
    requested.mode = FVM_MIC_ENHANCED_FULL_DUPLEX;
    requested.non_linear_processing = 0;
    CHECK(fvm_avm1_microphone_enhanced_request(context, first, &requested) == FVM_OK);
    CHECK(fvm_avm1_microphone_enhanced_complete(context, first_ticket, &applied) == FVM_NOT_FOUND);
    CHECK(fvm_avm1_microphone_enhanced_take(context, &ticket, &output) == FVM_OK &&
        ticket > first_ticket && output.mode == requested.mode && output.non_linear_processing == 0);
    FVM_MicrophoneEnhancedOptions invalid = requested;
    invalid.struct_size = 0;
    CHECK(fvm_avm1_microphone_enhanced_complete(context, ticket, &invalid) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_avm1_microphone_enhanced_report_voice(context, 1) == FVM_OK);
    CHECK(read(context, first).is_voice_detected == 1);
    CHECK(fvm_avm1_microphone_enhanced_complete(context, ticket, 0) == FVM_OK);
    CHECK(read(context, first).non_linear_processing == 1 && read(context, first).is_voice_detected == 1);
    CHECK(fvm_avm1_microphone_enhanced_complete(context, ticket, &requested) == FVM_NOT_FOUND);
    CHECK(fvm_avm1_microphone_enhanced_request(context, first, &requested) == FVM_OK);
    CHECK(fvm_avm1_microphone_enhanced_take(context, &ticket, &output) == FVM_OK);
    applied = output;
    applied.is_voice_detected = 0;
    CHECK(fvm_avm1_microphone_enhanced_complete(context, ticket, &applied) == FVM_OK);
    CHECK(read(context, first).echo_path_ms == 256 && read(context, first).is_voice_detected == 0);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    CHECK(read(context, first).non_linear_processing == 0);

    requested.mode = FVM_MIC_ENHANCED_HEADSET;
    CHECK(fvm_avm1_microphone_enhanced_request(context, first, &requested) == FVM_OK);
    CHECK(fvm_avm1_microphone_enhanced_take(context, &ticket, &output) == FVM_OK);
    const unsigned long retired_ticket = ticket;
    CHECK(fvm_avm1_set_microphone_source(context, "replacement") == FVM_OK);
    FVM_Object *second = context->avm1_microphone;
    CHECK(second && second != first);
    CHECK(fvm_avm1_microphone_enhanced_read(context, first, &output) == FVM_NOT_FOUND);
    CHECK(fvm_avm1_microphone_enhanced_adapter(context, modes, &applied) == FVM_OK);
    CHECK(fvm_avm1_microphone_enhanced_request(context, second, &requested) == FVM_OK);
    CHECK(fvm_avm1_microphone_enhanced_take(context, &ticket, &output) == FVM_OK && ticket > retired_ticket);
    CHECK(fvm_avm1_microphone_enhanced_complete(context, retired_ticket, &applied) == FVM_NOT_FOUND);
    CHECK(fvm_avm1_microphone_enhanced_adapter(context, 0, 0) == FVM_OK);
    CHECK(fvm_avm1_microphone_enhanced_complete(context, ticket, &output) == FVM_NOT_FOUND);
    CHECK(fvm_avm1_microphone_enhanced_read(context, second, &output) == FVM_NOT_FOUND);
    CHECK(fvm_gc_unpin(context, first) == FVM_OK);
    CHECK(fvm_avm1_set_microphone_source(context, 0) == FVM_OK);
    CHECK(fvm_avm1_microphone_enhanced_report_voice(context, 0) == FVM_NOT_FOUND);
    fvm_context_destroy(other);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    std::puts("PASS enhanced capture owner mailbox, confirmed settings, stale requests, replacement and GC");
    return EXIT_SUCCESS;
}
