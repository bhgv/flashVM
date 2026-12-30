/* Copyright (c) 2026 bhgv
 * [GC:] EN: Run a trusted C89 argument counter on one FlashVM owner thread.
 * A host pin keeps the old Function available for a call after revocation.
 * RU: Счётчик аргументов на C89 работает в одном потоке владельца FlashVM.
 * Хост закрепляет старую Function для проверки вызова после отзыва.
 */
#include "flashvm/fre.h"
#include "flashvm/function.h"
#include "flashvm/gc.h"
#include <stdio.h>
#include <stdlib.h>


/* EN: Return argc as a temporary Number or NULL on allocation failure.
 * No need to inspect the borrowed context, registration data or argv.
 * RU: Вернуть argc как временный Number либо NULL при ошибке выделения.
 * Заимствованные context, данные регистрации data и argv здесь не нужны. */
static FREObject count_args(FREContext context, void *data, uint32_t argc, FREObject argv[])
{
    FREObject value;
    (void)context;
    (void)data;
    (void)argv;
    if (FRENewObjectFromDouble((double)argc, &value) != FRE_OK)
    {
        return NULL;
    }
    return value;
}


/* EN: Publish a static array in table and its length in count. The same
 * registration works for any context, optional type and extension data.
 * RU: Передать статический массив в table и его размер в count. Регистрация
 * подходит для любого context, необязательного типа type и данных data. */
static void counter_init(void *data, const uint8_t *type, FREContext context,
    uint32_t *count, const FRENamedFunction **table)
{
    static const FRENamedFunction functions[] = {
        {(const uint8_t *)"count", NULL, count_args}
    };
    (void)data;
    (void)type;
    (void)context;
    *count = 1;
    *table = functions;
}


/* EN: Supply init without extension data or a context finalizer in finish.
 * RU: Задать init без данных расширения data и финализатора контекста finish. */
static void initialize(void **data, FREContextInitializer *init, FREContextFinalizer *finish)
{
    *data = NULL;
    *init = counter_init;
    *finish = NULL;
}


/* [GC:] EN: Use the borrowed owner on its thread. Call the counter, dispose
 * the context, check the pinned Function, then close the extension. Return
 * nonzero only if all operations, including cleanup, behaved as expected.
 * RU: В потоке владельца owner вызвать счётчик, завершить контекст, проверить
 * закреплённую Function и закрыть расширение. Ненулевой результат означает,
 * что все операции с заимствованным owner, включая очистку, прошли успешно. */
static int run_counter(FVM_Context *owner)
{
    FVM_FREExtension *extension;
    FVM_FREContext *context;
    FVM_Object *fn;
    FVM_Value args[2];
    FVM_Value result;
    int passed = 0;
    int pinned = 0;
    if (fvm_fre_extension_open(owner, initialize, NULL, &extension) != FVM_OK)
    {
        fputs("Cannot open the counter extension.\n", stderr);
        return 0;
    }
    if (fvm_fre_context_create(extension, NULL, &context) != FVM_OK)
    {
        fputs("Cannot create the counter context.\n", stderr);
    }
    else
    {
        if (fvm_fre_context_function(context, "count", 5, &fn) == FVM_OK &&
            fvm_gc_pin(owner, fn) == FVM_OK)
        {
            pinned = 1;
            fvm_value_number(&args[0], 10);
            fvm_value_number(&args[1], 20);
            if (fvm_function_invoke(owner, fn, NULL, 2, args, &result) == FVM_OK &&
                result.type == FVM_VALUE_NUMBER && result.number == 2.0)
            {
                printf("count(10, 20) = %.0f\n", result.number);
                passed = 1;
            }
            else
            {
                fputs("Expected the Number 2.\n", stderr);
            }
        }
        else
        {
            fputs("Cannot find or pin count.\n", stderr);
        }
        if (fvm_fre_context_dispose(context) != FVM_OK)
        {
            fputs("Cannot dispose the counter context.\n", stderr);
            passed = 0;
        }
        if (pinned)
        {
            if (passed && (fvm_gc_collect(owner, NULL) != FVM_OK ||
                fvm_function_invoke(owner, fn, NULL, 2, args, &result) != FVM_NOT_FOUND))
            {
                fputs("Expected FVM_NOT_FOUND after disposal and collection.\n", stderr);
                passed = 0;
            }
            if (fvm_gc_unpin(owner, fn) != FVM_OK)
            {
                fputs("Cannot release the host pin.\n", stderr);
                passed = 0;
            }
        }
    }
    if (fvm_fre_extension_close(extension) != FVM_OK)
    {
        fputs("Cannot close the counter extension.\n", stderr);
        return 0;
    }
    return passed;
}


/* EN: Own the runtime and VM until the counter finishes. Exit successfully
 * only after checking both the live and revoked calls on this thread.
 * RU: Владеть средой и VM до завершения примера. Успех требует проверки
 * вызовов до и после отзыва в этом потоке. */
int main(void)
{
    FVM_Config config;
    FVM_Runtime *runtime;
    FVM_Context *owner;
    int passed = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        fputs("Cannot create the runtime.\n", stderr);
        return EXIT_FAILURE;
    }
    if (fvm_context_create(runtime, &owner) == FVM_OK)
    {
        passed = run_counter(owner);
        fvm_context_destroy(owner);
    }
    else
    {
        fputs("Cannot create the owner VM.\n", stderr);
    }
    fvm_runtime_destroy(runtime);
    if (passed)
    {
        puts("Revoked count returned FVM_NOT_FOUND.");
    }
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
