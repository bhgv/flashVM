/* Copyright (c) 2027 bhgv
 * EN: A no-link stack module with an independent allocation per open.
 * RU: Независимый модуль стека с отдельным состоянием для каждого открытия.
 */
#include "flashvm/native_module.h"
#include <stdlib.h>


/* EN: Lifecycle counters owned by host. RU: Счётчики жизненного цикла хоста. */
typedef struct Counters
{
    unsigned int opened; /* Successful opens / Успешные открытия. */
    unsigned int closed; /* Releases / Освобождения. */
    int fail;            /* Reject construction / Отказ создания. */
} Counters;


/* EN: Allocate one private counter. RU: Создать отдельный счётчик. */
typedef struct State
{
    Counters *host; /* Borrowed host data / Данные хоста. */
    double calls;   /* Per-instance counter / Счётчик экземпляра. */
} State;


/* EN: On success transfer private state; fail before allocating.
 * RU: При успехе передать состояние, при отказе не выделять память. */
static FVM_Result begin(void *userdata, void **out)
{
    Counters *host = (Counters *)userdata;
    State *state;
    if (!host || host->fail)
    {
        return FVM_INVALID_ARGUMENT;
    }
    state = (State *)malloc(sizeof(*state));
    if (!state)
    {
        return FVM_OUT_OF_MEMORY;
    }
    state->host = host;
    state->calls = 0;
    ++host->opened;
    *out = state;
    return FVM_OK;
}


/* EN: Release state on detach or close. RU: Освободить состояние при detach или close. */
static void end(void *data)
{
    State *state = (State *)data;
    ++state->host->closed;
    free(state);
}


/* EN: Verify context identity and strict argument, then return a counter.
 * RU: Проверить контекст и аргумент, вернуть значение счётчика. */
static int increment(FVM_Context *context, FVM_Stack *stack, const FVM_NativeModuleCallV2 *call)
{
    State *state = (State *)call->state;
    const FVM_NativeApiV1 *api = &call->api->v2.v1;
    double number;
    FVM_Result result;
    if (context != api->stack_context(stack) || api->stack_size(stack) != 1 ||
        api->stack_checknumber(stack,1,&number) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = api->stack_pushnumber(stack,number+state->calls);
    if (result != FVM_OK)
    {
        return result;
    }
    ++state->calls;
    return 1;
}


/* EN: Return a rooted table with a counted UTF-8 field.
 * RU: Вернуть удерживаемую таблицу со строковым полем с длиной. */
static int table(FVM_Context *context, FVM_Stack *stack, const FVM_NativeModuleCallV2 *call)
{
    const FVM_NativeApiV1 *api = &call->api->v2.v1;
    const char text[] = {'a',0,'b'};
    FVM_Result status;
    (void)context;
    status = api->stack_newtable(stack);
    if (status == FVM_OK)
    {
        status = api->stack_pushstring_bytes(stack,text,sizeof(text));
    }
    if (status == FVM_OK)
    {
        status = api->stack_setfield_bytes(stack,-2,"value",5);
    }
    return status == FVM_OK ? 1 : status;
}


/* EN: Invalid result count. RU: Неверное число результатов. */
static int invalid(FVM_Context *context, FVM_Stack *stack, const FVM_NativeModuleCallV2 *call)
{
    (void)context;
    (void)stack;
    (void)call;
    return 2;
}

static const FVM_NativeModuleExportV2 entries[] = {
    {"moduleAdd",9,increment}, {"moduleTable",11,table}, {"moduleInvalid",13,invalid}
}; /* EN/RU: Immutable exports / неизменяемые экспорты. */

FVM_NATIVE_MODULE_PUBLIC const FVM_NativeModuleDescriptorV2 flashvm_native_module_v2 = {
    sizeof(FVM_NativeModuleDescriptorV2), FVM_NATIVE_MODULE_VERSION_2, FVM_ABI_VERSION,
    FVM_NATIVE_API_VERSION_3, sizeof(entries)/sizeof(entries[0]), entries, begin, end
};
