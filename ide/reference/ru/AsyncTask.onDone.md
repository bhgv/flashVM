# AsyncTask.onDone

[English](../en/AsyncTask.onDone.md)

Зарегистрировать одно уведомление о завершении отдельной задачи.

## Синтаксис

```actionscript
task.onDone(callback:Function):Void
task.onDone(null):Void
```

## Параметры

- `callback` — Функция того же контекста получает результат [poll](AsyncTask.poll.md) с `done=true`. Новая подписка заменяет предыдущую. Передайте `null`, чтобы снять подписку до постановки уведомления в очередь.

## Результат и ошибки

Возвращает `undefined`. Владелец ставит вызов в очередь после применения принятых обновлений захваченных переменных. Ошибка и отмена тоже передают итоговый статус. Подписка на завершённую задачу ставит новое уведомление в очередь. Сохраняйте ссылку на задачу до постановки вызова в очередь.

## Доступность

Расширение FlashVM для AS1/AS2. Парный плеер подключает `Async`. При встраивании хост вызывает `fvm_async_install` и обслуживает очередь таймеров владельца.

## Пример

Владелец выведет `42`, продолжая обслуживать планировщик.

```actionscript
var task = asinc { return 42; };
task.onDone(function(result) {
    if (!result.status) {
        trace(result.value);
    }
});
```

[AsyncTask](AsyncTask.md) · [AsyncTask.cancel](AsyncTask.cancel.md) · [Руководство по реализации](../../../flashVM/doc/ASINC_ON_DONE.ru.md) · [Реализация](../../../flashVM/src/standard/async_tasks.cpp)
