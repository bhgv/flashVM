/* Copyright (c) 2026 bhgv
 * EN: C90 owner negotiation example using a deliberately explicit test adapter.
 * RU: Пример согласования C90 с явно указанным тестовым адаптером.
 */
#include "flashvm/avm1_microphone.h"
#include "flashvm/standard.h"
#include "flashvm/value.h"
#include <stdio.h>
#include <stdlib.h>

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "enhanced microphone line %d: %s\n", __LINE__, #condition); \
    result = EXIT_FAILURE; goto cleanup; } } while (0) /* Cleanup on failure / Очистка при отказе. */


/* EN: Demonstrate registration, request/confirmation and cleanup without
 * a physical device. Returns nonzero on any failed contract check.
 * RU: Регистрация, запрос/подтверждение и очистка без реального устройства.
 * Возвращает ненулевой код при нарушении контракта. */
int main(void)
{
    FVM_Config config;                       /* VM defaults / Параметры VM. */
    FVM_Runtime *runtime = 0;                /* Runtime owner / Владение runtime. */
    FVM_Context *context = 0;                /* Owner context / Контекст владельца. */
    FVM_Value klass, microphone;             /* Standard class and live receiver / Класс и объект. */
    FVM_MicrophoneEnhancedOptions applied;   /* Effective copy / Фактическая копия. */
    FVM_MicrophoneEnhancedOptions request;   /* Requested copy / Копия запроса. */
    unsigned long ticket = 0;                /* Owner request ID / ID запроса. */
    int result = EXIT_SUCCESS;               /* Program status / Итог программы. */

    CHECK(fvm_config_init(&config) == FVM_OK);
    CHECK(fvm_runtime_create(&config, &runtime) == FVM_OK);
    CHECK(fvm_context_create(runtime, &context) == FVM_OK);
    CHECK(fvm_standard_install(context) == FVM_OK);
    CHECK(fvm_avm1_set_microphone_source(context, "Fixture only") == FVM_OK);
    CHECK(fvm_get_global(context, "Microphone", &klass) == FVM_OK && klass.type == FVM_VALUE_OBJECT);
    CHECK(fvm_object_call(context, klass.object, "get", 0, 0, &microphone) == FVM_OK &&
        microphone.type == FVM_VALUE_OBJECT);
    CHECK(fvm_avm1_microphone_enhanced_init(&applied) == FVM_OK);
    CHECK(fvm_avm1_microphone_enhanced_read(context, microphone.object, &applied) == FVM_NOT_FOUND);

    /* EN: A real adapter registers only after successful DSP initialization.
     * Here the explicitly simulated adapter accepts the supported settings.
     * RU: Реальный адаптер регистрируется после успешной инициализации DSP.
     * Здесь явно тестовый адаптер принимает поддерживаемые параметры. */
    CHECK(fvm_avm1_microphone_enhanced_adapter(context,
        FVM_MIC_ENHANCED_MODE_FULL_DUPLEX | FVM_MIC_ENHANCED_MODE_HEADSET, &applied) == FVM_OK);
    request = applied;
    request.mode = FVM_MIC_ENHANCED_HEADSET;
    request.echo_path_ms = 256;
    CHECK(fvm_avm1_microphone_enhanced_request(context, microphone.object, &request) == FVM_OK);
    CHECK(fvm_avm1_microphone_enhanced_read(context, microphone.object, &applied) == FVM_OK &&
        applied.mode == FVM_MIC_ENHANCED_FULL_DUPLEX);
    CHECK(fvm_avm1_microphone_enhanced_take(context, &ticket, &request) == FVM_OK);
    CHECK(ticket != 0 && request.echo_path_ms == 256);
    /* EN: Confirm only what the actual processor accepted.
     * RU: Подтвердить только действительно принятые процессором параметры. */
    CHECK(fvm_avm1_microphone_enhanced_complete(context, ticket, &request) == FVM_OK);
    CHECK(fvm_avm1_microphone_enhanced_read(context, microphone.object, &applied) == FVM_OK &&
        applied.mode == FVM_MIC_ENHANCED_HEADSET && applied.echo_path_ms == 256);
    CHECK(fvm_avm1_microphone_enhanced_adapter(context, 0, 0) == FVM_OK);
    CHECK(fvm_avm1_set_microphone_source(context, 0) == FVM_OK);
    puts("PASS C90 enhanced microphone negotiation (fixture, not physical AEC)");

cleanup:
    if (context)
    {
        fvm_context_destroy(context);
    }
    if (runtime)
    {
        fvm_runtime_destroy(runtime);
    }
    return result;
}
