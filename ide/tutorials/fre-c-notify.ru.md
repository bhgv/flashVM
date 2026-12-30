# 5. Принимаем событие и вызываем add

[English](fre-c-notify.md) · [Курс](fre-c-start.ru.md) · [API](fre-c-api-context.ru.md)

![Первое уведомление ждёт в очереди на 64 записи, пока его не прочитает владелец](images/fre-c-notify.svg)

Переходим к коду хоста в той же программе. Допишите `run` в `meter.c`. В шестом уроке передадим сюда владельца VM, экземпляр контекста и найденную в нём Function.

```c
/* EN: Consume the initial event and check two calls on the owner thread.
 * RU: Принять начальное событие и проверить два вызова у владельца. */
static int run(FVM_Context *owner, FVM_FREContext *ctx, FVM_Object *fn)
{
    FVM_FREStatus event;
    FVM_Value arg, out;
    int i;
    if (fvm_fre_context_poll_status(ctx, &event) != FVM_OK ||
        strcmp(event.code, "meter.ready") || strcmp(event.level, "info"))
    {
        return 0;
    }
    printf("%s %s\n", event.code, event.level);
    for (i = 0; i < 2; ++i)
    {
        fvm_value_number(&arg, i == 0 ? 7 : 5);
        if (fvm_function_invoke(owner, fn, NULL, 1, &arg, &out) != FVM_OK ||
            out.type != FVM_VALUE_NUMBER || out.number != (i == 0 ? 7 : 12))
        {
            return 0;
        }
        printf("add(%.0f) = %.0f\n", arg.number, out.number);
    }
    return 1;
}
```

## Получите первое уведомление

Вызов внутри `start` копирует две строки в очередь контекста. Окончание Async означает отложенную доставку. Новый поток при этом не создаётся. Мы отправили событие во время инициализации. Рабочий поток тоже может отправить его по действующему токену контекста без входа в ActionScript.

Свободный поток владельца VM вызывает [poll_status](../../flashVM/doc/FVM_FRE_CONTEXT_POLL_STATUS.ru.md). При успехе обе строки уже скопированы в `event`. Повторное чтение пустой очереди вернуло бы `FVM_NOT_FOUND`. Если чтение не удалось, вычисление условия остановится до обращения к неинициализированным полям.

Для слушателя AS3 **замените** это чтение на [dispatch_status](../../flashVM/doc/FVM_FRE_CONTEXT_DISPATCH_STATUS.ru.md) с подходящим EventDispatcher из AVM2. Каждая операция извлекает одно событие. Подробности в [правилах доставки](fre-c-api-status.ru.md).

## Если слушатель бросил исключение

В [тесте доставки AVM2](../../flashVM/tests/fre_status_avm2.cpp) в очереди стоят A и B. Слушатель сохраняет A и бросает его как исключение. Хост получает `FVM_EXCEPTION`, читает значение через [fvm_exception_get](../../flashVM/include/flashvm/exception.h#L66), обрабатывает его и вызывает [fvm_exception_clear](../../flashVM/include/flashvm/exception.h#L74). Запись слушателя переживает сборку мусора. Теперь poll вернёт B, а следующая доставка даст `FVM_NOT_FOUND`. При ручном повторе A можно дважды выполнить одно действие. Если же получатель изначально недопустим, A остаётся в очереди.

## Проверьте два результата

В хосте [функция вызова](../../flashVM/include/flashvm/function.h) получает пустого получателя, один аргумент и отдельный выход. Код `FVM_OK` говорит, что вызов завершился. Сам метод мог вернуть null. Перед сравнением чисел проверьте тип.

Замените второе приращение на −5, а вторую ожидаемую сумму на 2. Если изменить только приращение, тест должен сообщить об ошибке. Верните исходные числа к последнему уроку. В [тесте AVM2](../../flashVM/tests/fre_context.cpp) показан вызов полученной Function из скрипта.

[Назад](fre-c-state.ru.md) · [Дальше](fre-c-dispose.ru.md)
