/* Copyright (c) 2027 bhgv
 * EN: V1 namespace fixture with independent caller-supplied state and invalid variants.
 * RU: Модуль V1 с независимым состоянием хоста и ошибочными вариантами имён.
 */
#include "flashvm/native_module.h"


/* EN: Increment the borrowed counter and return it through the negotiated ABI.
 * RU: Увеличить заимствованный счётчик и вернуть его через согласованный ABI. */
static FVM_Result increment(FVM_Context *context, FVM_Object *receiver, unsigned int argc,
    const FVM_Value *argv, FVM_Value *out, void *userdata)
{
    const FVM_NativeModuleCallV1 *call = (const FVM_NativeModuleCallV1 *)userdata;
    unsigned int *counter = (unsigned int *)call->userdata;
    (void)context;
    (void)receiver;
    (void)argv;
    if (!counter || argc)
    {
        return FVM_INVALID_ARGUMENT;
    }
    ++*counter;
    call->api->v2.v1.value_number(out, *counter);
    return FVM_OK;
}

#if defined(FVM_TEST_DUPLICATE)
#define SECOND_NAME "inc" /* Duplicate export / Повторный экспорт. */
#elif defined(FVM_TEST_PROTO)
#define SECOND_NAME "__proto__" /* Reserved prototype / Зарезервированный прототип. */
#else
#define SECOND_NAME "next" /* Another valid method / Другой допустимый метод. */
#endif

static const FVM_NativeModuleExportV1 entries[] = {
    {"inc", 3, increment}, {SECOND_NAME, sizeof(SECOND_NAME)-1, increment}
}; /* EN: Immutable exported methods. RU: Неизменные методы. */

FVM_NATIVE_MODULE_PUBLIC const FVM_NativeModuleDescriptorV1 flashvm_native_module_v1 = {
    sizeof(FVM_NativeModuleDescriptorV1), FVM_NATIVE_MODULE_VERSION_1, FVM_ABI_VERSION,
    FVM_NATIVE_API_VERSION_3, sizeof(entries)/sizeof(entries[0]), entries
};
