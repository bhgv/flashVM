/* Copyright (c) 2026 bhgv
 * EN: Register a C callback through a copied native API table; no loader needed.
 * RU: Зарегистрировать C-callback через копию таблицы API без загрузчика.
 */
#include "flashvm/native_api.h" /* EN: Existing callback types and table negotiation. RU: Типы callback и согласование. */
#include <stdio.h>             /* EN: Print the result. RU: Вывести результат. */


static FVM_NativeApiV1 Api; /* EN: Library-local copy of host functions. RU: Локальная копия функций хоста. */


/* EN: One local C callback. context/self borrowed, args counted; result belongs
 * to invocation, userdata unused. Return FVM_INVALID_ARGUMENT for bad input.
 * RU: Локальный C callback. context/self заимствованы, args с длиной; результат
 * принадлежит вызову, userdata не нужен. При ошибке FVM_INVALID_ARGUMENT. */
static FVM_Result twice(FVM_Context *context, FVM_Object *self, unsigned int argc,
    const FVM_Value *args, FVM_Value *result, void *userdata)
{ /* EN: A callback uses only the negotiated table. RU: Callback использует только таблицу. */
    (void)context; /* EN: No context operation in this example. RU: Контекст не используется. */
    (void)self;    /* EN: Receiver is unused. RU: Получатель не нужен. */
    (void)userdata; /* EN: No host-owned capture. RU: Захвата хоста нет. */
    if (argc != 1 || args[0].type != FVM_VALUE_NUMBER) /* EN: Check before reading. RU: Проверить до чтения. */
    { /* EN: Reject incorrect argument type/count. RU: Отклонить неверный тип/число. */
        return FVM_INVALID_ARGUMENT; /* EN: A normal status, not longjmp. RU: Статус, не longjmp. */
    } /* EN: Exactly one valid Number. RU: Ровно один Number. */
    Api.value_number(result, args[0].number * 2.0); /* EN: Initialize return Number. RU: Инициализировать Number. */
    return FVM_OK; /* EN: Success. RU: Успех. */
} /* EN: The callback does not retain argv. RU: Callback не сохраняет argv. */


/* EN: Host creates a context, negotiates the table, registers and calls twice.
 * RU: Хост создаёт контекст, согласует таблицу, регистрирует и вызывает twice. */
int main(void)
{ /* EN: Host owns the lifetime of runtime and context. RU: Хост владеет временем жизни. */
    FVM_Config config;       /* EN: Runtime configuration. RU: Конфигурация runtime. */
    FVM_Runtime *runtime = 0; /* EN: Null before creation. RU: NULL до создания. */
    FVM_Context *context = 0; /* EN: Null before creation. RU: NULL до создания. */
    FVM_Value argument;     /* EN: Borrowed callback argument. RU: Заимствованный аргумент. */
    FVM_Value result;       /* EN: Returned value. RU: Возвращённое значение. */
    int ok;                 /* EN: Aggregate status. RU: Итоговый статус. */

    Api.struct_size = sizeof(Api); /* EN: Explicit v1 shape. RU: Явный размер v1. */
    ok = fvm_native_api_query(FVM_NATIVE_API_VERSION_1, FVM_ABI_VERSION, &Api) == FVM_OK &&
        fvm_config_init(&config) == FVM_OK &&
        fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK; /* EN: Stop on first failure. RU: Стоп при первой ошибке. */
    if (ok) /* EN: Only use pointers after negotiation. RU: Использовать адреса после согласования. */
    { /* EN: Install a context-local callback; no traced capture needed. RU: Локальный callback без захвата. */
        Api.value_number(&argument, 21); /* EN: Number passed by value. RU: Number по значению. */
        ok = Api.register_function_rooted_bytes(context, "twice", 5, twice, 0, 0) == FVM_OK &&
            Api.call_bytes(context, "twice", 5, 1, &argument, &result) == FVM_OK &&
            result.type == FVM_VALUE_NUMBER && result.number == 42; /* EN: Check type and result. RU: Проверить тип и итог. */
    } /* EN: Native return has been checked. RU: Нативный результат проверен. */
    if (ok) /* EN: Print only a verified result. RU: Вывести только проверенный итог. */
    { /* EN: Read the Number. RU: Прочитать Number. */
        printf("Native ABI v%lu: twice(21) = %.0f\n", Api.version, result.number); /* EN: Actual version and sum. RU: Фактическая версия и число. */
    } /* EN: Report complete. RU: Отчёт готов. */
    if (context) /* EN: Release context and its registrations first. RU: Сначала контекст и регистрации. */
    { /* EN: No callback can be retained after context teardown. RU: После уничтожения контекста callback не сохраняются. */
        fvm_context_destroy(context); /* EN: Destroy owned context. RU: Уничтожить контекст. */
    } /* EN: Context gone. RU: Контекст уничтожен. */
    if (runtime) /* EN: Runtime may have been created before failure. RU: Runtime мог создаться до ошибки. */
    { /* EN: All contexts already destroyed. RU: Контексты уже уничтожены. */
        fvm_runtime_destroy(runtime); /* EN: Release runtime. RU: Освободить runtime. */
    } /* EN: No owned runtime remains. RU: Runtime больше нет. */
    return ok ? 0 : 1; /* EN: Host exit status. RU: Статус завершения хоста. */
} /* EN: End of example. RU: Конец примера. */
