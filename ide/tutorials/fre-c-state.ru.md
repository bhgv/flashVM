# 4. Регистрируем метод в каждом контексте

[English](fre-c-state.md) · [Курс](fre-c-start.ru.md) · [API](fre-c-api-context.ru.md)

![Одна таблица методов и два независимых счётчика](images/fre-c-state.svg)

Добавьте этот код в `meter.c` после `add`. Одно расширение может обслуживать несколько окон. Оба окна вызывают одну и ту же функцию C. Для независимых сумм каждому окну нужен свой контекст.

```c
/* EN: Export one method and signal readiness to the owner.
 * RU: Опубликовать один метод и сообщить владельцу о готовности. */
static void start(void *data, const uint8_t *type, FREContext ctx,
    uint32_t *count, const FRENamedFunction **table)
{
    static const FRENamedFunction methods[] = {
        {(const uint8_t *)"add", NULL, add}
    };
    (void)data;
    (void)type;
    *table = methods;
    *count = 1;
    if (FREDispatchStatusEventAsync(ctx, (const uint8_t *)"meter.ready",
        (const uint8_t *)"info") != FRE_OK)
    {
        *table = NULL;
    }
}

/* EN: Use the context's own script slot. No native allocations.
 * RU: Данные в слоте контекста. Нативных выделений нет. */
static void initialize(void **data, FREContextInitializer *init,
    FREContextFinalizer *finish)
{
    *data = NULL;
    *init = start;
    *finish = NULL;
}
```

## Прочтите инициализаторы снизу вверх

При [открытии расширения](../../flashVM/doc/FVM_FRE_EXTENSION_OPEN.ru.md) функция `initialize` назначает `start` инициализатором контекста. Общие данные и финализатор контекста нам не нужны. Слотом ActionScript управляет VM. Если выделяете нативный буфер, сохраните его через [FRESetContextNativeData](../../flashVM/doc/FRESETCONTEXTNATIVEDATA.ru.md) и освободите в финализаторе контекста.

При [создании контекста](../../flashVM/doc/FVM_FRE_CONTEXT_CREATE.ru.md) функция `start` получает необязательный тип и действующий FREContext. Через `table` и `count` она передаёт хосту одну запись. В ней идут имя метода, необязательные данные этого метода и адрес функции. Таблица статическая, поскольку хост читает её после возврата из `start`. Имя копируется. Хост обязан сохранить код и functionData до завершения финализатора.

## Сообщите о готовности

Инициализатор ставит в очередь `meter.ready`. В пятом уроке хост примет это событие. Для нашего примера доставка в очередь обязательна. Инициализатор возвращает void, поэтому при отказе намеренно оставляем число записей равным единице и обнуляем указатель таблицы. Проверка отклонит неполную регистрацию с `FVM_UNSUPPORTED` и отменит создание контекста. Ноль записей означал бы успешное создание контекста без методов.

## Проверьте изоляцию

Создайте на одном расширении контексты A и B. Найдите `add` отдельно в каждом. Передайте A число 7, B число 2 и A число 5. Ожидаются 7, 2 и 12. Общая статическая сумма дала бы 7, 9 и 14. См. [справочник контекстов](fre-c-api-context.ru.md) и [проверки регистрации](../../flashVM/tests/fre_tables.cpp).

[Назад](fre-c-counter.ru.md) · [Дальше](fre-c-notify.ru.md)
