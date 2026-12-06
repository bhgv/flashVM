# Async.cancel

[English](../en/Async.cancel.md)

Убрать отложенный вызов из очереди планировщика того же контекста.

## Синтаксис

```actionscript
Async.cancel(id:Number):Void
```

## Параметры

- `id` — Числовой ID, возвращённый [Async.post](Async.post.md). Отложенные вызовы и таймеры используют общее пространство ID.

## Результат и ошибки

Возвращает `undefined`. Отсутствующий или уже обработанный ID ничего не меняет. Начавшийся колбэк завершится штатно. Для отдельного потока вызывайте [AsyncTask.cancel](AsyncTask.cancel.md).

## Доступность

Расширение FlashVM для AS1/AS2. Парный плеер подключает `Async`. При встраивании хост вызывает `fvm_async_install` и обслуживает очередь таймеров владельца.

## Пример

Отмена на том же такте убирает вызов и вывод `pending`.

```actionscript
var id = Async.post(function() {
    trace("pending");
});
Async.cancel(id);
```

[Руководство по реализации](../../../flashVM/doc/ASYNC.md) · [Реализация](../../../flashVM/src/standard/timers.cpp)
