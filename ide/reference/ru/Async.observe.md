# Async.observe

[English](../en/Async.observe.md)

Подписаться на принятые публикации `asinc` для переменной в текущей лексической области.

## Синтаксис

```actionscript
Async.observe(name:String, callback:Function):Void
Async.observe(name:String, null):Void
```

## Параметры

- `name` — Точное имя существующей лексической привязки. Среда определяет её владельца при подписке.
- `callback` — Функция получает `(previous, current, name, writer, version)` после публикации. `writer` — ID задачи, либо ноль для владельца. `null` отменяет подписку.

## Результат и ошибки

Возвращает `undefined`. Повторная подписка заменяет предыдущую. Владелец вызывает функцию из своего планировщика с отделёнными копиями объектов. Неизвестная привязка или недопустимая функция дают ошибку при регистрации. `counter.onChangeVarAsinc(callback)` — форма той же операции в исходном коде.

## Доступность

Расширение FlashVM для AS1/AS2. Парный плеер подключает `Async`. При встраивании хост вызывает `fvm_async_install` и обслуживает очередь таймеров владельца.

## Пример

Обслуживайте очередь владельца до принятия обновления потока. Подписка выведет `42`.

```actionscript
var counter = 0;
Async.observe("counter", function(before, current) {
    trace(current);
});
var job = asinc {
    counter = 42;
    return counter;
};
```

[Async.wait](Async.wait.md) · [AsyncTask.onDone](AsyncTask.onDone.md) · [Руководство по реализации](../../../flashVM/doc/ASINC_TASK.ru.md) · [Реализация](../../../flashVM/src/standard/async_observers.cpp)
