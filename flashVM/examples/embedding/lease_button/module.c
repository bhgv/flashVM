/* Copyright (c) 2026 bhgv
 * EN: Tutorial local C extension. Uses only the negotiated ABI table.
 * RU: Учебное локальное C-расширение. Использует согласованную таблицу ABI.
 */
#include "flashvm/native_module.h" /* Public ABI / Открытый ABI. */


/* EN: Add 100 to the supplied number. The receiver is intentionally unused.
 * RU: Прибавить 100 к переданному числу. Получатель не используется. */
static FVM_Result plus100(FVM_Context *context, FVM_Object *receiver, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *userdata)
{
    const FVM_NativeModuleCallV1 *call = (const FVM_NativeModuleCallV1 *)userdata; /* Host table / Таблица хоста. */
    (void)context; /* No additional VM access / Без других обращений к VM. */
    (void)receiver; /* Button's implementation is private / Детали кнопки скрыты. */
    if (!call || !call->api || argc != 1 || !args || args[0].type != FVM_VALUE_NUMBER) { /* Validate call / Проверка. */
        return FVM_INVALID_ARGUMENT; /* Refuse invalid input / Отказ. */
    } /* All arguments now checked / Аргументы проверены. */
    call->api->v2.v1.value_number(out, args[0].number + 100); /* Return result using table / Ответ через ABI. */
    return FVM_OK; /* Caller receives Number / Вызывающий получает Number. */
} /* End of export / Конец экспорта. */


static const FVM_NativeModuleExportV1 exports[] = { /* One declared export / Один экспорт. */
    {"plus100", sizeof("plus100") - 1, plus100} /* Name, length, callback / Имя, длина, callback. */
}; /* Immutable for the library lifetime / Неизменно до выгрузки. */

FVM_NATIVE_MODULE_PUBLIC const FVM_NativeModuleDescriptorV1 flashvm_native_module_v1 = { /* Negotiated descriptor / Дескриптор. */
    sizeof(FVM_NativeModuleDescriptorV1), FVM_NATIVE_MODULE_VERSION_1, FVM_ABI_VERSION, /* Layout and core ABI / Раскладка и ABI. */
    FVM_NATIVE_API_VERSION_3, sizeof(exports) / sizeof(exports[0]), exports /* Table version and exports / Версия и экспорты. */
}; /* OS loader resolves this data symbol / Символ данных для загрузчика. */
