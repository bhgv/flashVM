/* Copyright (c) 2026 bhgv
 * EN: No-link native module exports using only the supplied ABI table.
 * RU: Экспорты модуля без линковки, только через переданную таблицу ABI.
 */
#include "contract.h"
#include <string.h>


/* [GC:] EN: Exercise both guest call and attempted self-unload.
 * RU: Проверить гостевой вызов и попытку самовыгрузки. */
static FVM_Result add(FVM_Context *context, FVM_Object *receiver, unsigned int argc,
    const FVM_Value *argv, FVM_Value *out, void *userdata)
{
    const FVM_NativeModuleCallV1 *call = (const FVM_NativeModuleCallV1 *)userdata;
    State *state = (State *)call->userdata;
    (void)context;
    if (!call->api || call->api->version != FVM_NATIVE_API_VERSION_3 ||
        (argc != 1 && argc != 2 && argc != 3) || argv[0].type != FVM_VALUE_NUMBER ||
        (argc == 2 && (receiver != state->collection || argv[1].type != FVM_VALUE_NUMBER)) ||
        (argc == 3 && (receiver != state->receiver || argv[1].type != FVM_VALUE_NUMBER ||
            argv[2].type != FVM_VALUE_OBJECT || argv[2].object != state->collection)) ||
        state->close(state->module) != FVM_INVALID_ARGUMENT)
    {
        return FVM_ERROR;
    }
    ++state->calls;
    ++state->blocked;
    call->api->v2.v1.value_number(out, argc == 2 ? argv[0].number - argv[1].number : argv[0].number + 40);
    return FVM_OK;
}


/* EN: Match counted or legacy text without reading beyond its byte length.
 * RU: Сравнить строку с длиной либо legacy без чтения за границей. */
static int equal_text(const FVM_Value *value,const char *expected)
{
    size_t length = strlen(expected);
    return value->type == FVM_VALUE_STRING && value->string &&
        (value->string_size == length || (value->string_size == (size_t)-1 &&
            strlen(value->string) == length)) && !memcmp(value->string,expected,length);
}


/* EN: Second entry proves active-close rollback preserves the whole group.
 * RU: Вторая точка показывает сохранение всей группы при отказе close. */
static FVM_Result second(FVM_Context *context, FVM_Object *receiver, unsigned int argc,
    const FVM_Value *argv, FVM_Value *out, void *userdata)
{
    const FVM_NativeModuleCallV1 *call = (const FVM_NativeModuleCallV1 *)userdata;
    State *state = (State *)call->userdata;
    (void)context;
    if (argc == 1 && receiver == state->receiver && argv[0].type == FVM_VALUE_OBJECT &&
        argv[0].object && (!state->collection || argv[0].object == state->collection) &&
        state->close(state->module) == FVM_INVALID_ARGUMENT)
    {
        ++state->calls;
        ++state->blocked;
        call->api->v2.v1.value_undefined(out);
        return FVM_OK;
    }
    if ((argc == 3 || argc == 5) && receiver == state->receiver &&
        equal_text(argv,"ba") && equal_text(argv+argc-1,"ababa") &&
        argv[argc-2].type == FVM_VALUE_NUMBER &&
        ((argc == 3 && state->text_calls == 0 && argv[argc-2].number == 1) ||
         (argc == 5 && state->text_calls > 0 && state->text_calls < 3 &&
            argv[argc-2].number == (state->text_calls == 1 ? 1 : 3) &&
            equal_text(argv+1,"b") && argv[2].type == FVM_VALUE_UNDEFINED)) &&
        state->close(state->module) == FVM_INVALID_ARGUMENT)
    {
        ++state->calls;
        ++state->blocked;
        ++state->text_calls;
        return call->api->v2.v1.value_string_bytes(out,"$&\0",3);
    }
    if (argc == 3 && receiver == state->receiver && argv[0].type == FVM_VALUE_NUMBER &&
        argv[1].type == FVM_VALUE_NUMBER && argv[2].type == FVM_VALUE_OBJECT &&
        argv[2].object == state->collection && state->close(state->module) == FVM_INVALID_ARGUMENT)
    {
        ++state->calls;
        ++state->blocked;
        call->api->v2.v1.value_boolean(out, argv[0].number > 2);
        return FVM_OK;
    }
    if (argc)
    {
        return FVM_INVALID_ARGUMENT;
    }
    ++state->calls;
    call->api->v2.v1.value_number(out, 17);
    return FVM_OK;
}

static const FVM_NativeModuleExportV1 exports[] = {
    {"moduleSecond", 12, second},
    {"moduleAdd", 9, add},
    {"invalid", 7, NULL}
};

#ifdef FVM_TEST_WRONG_MODULE_ABI
#define TEST_ABI (FVM_ABI_VERSION + 1)
#else
#define TEST_ABI FVM_ABI_VERSION
#endif

/* EN: Data symbol, not a directly linked VM function.
 * RU: Символ данных, не напрямую связанная функция VM. */
FVM_NATIVE_MODULE_PUBLIC const FVM_NativeModuleDescriptorV1 flashvm_native_module_v1 = {
    sizeof(FVM_NativeModuleDescriptorV1), FVM_NATIVE_MODULE_VERSION_1, TEST_ABI,
    FVM_NATIVE_API_VERSION_3, sizeof(exports) / sizeof(exports[0]), exports
};
