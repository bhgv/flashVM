# Async.wrap

[English](../en/Async.wrap.md)

Создать функцию, запускающую отдельный поток при каждом вызове. Эту операцию использует синтаксис `asinc function`.

## Синтаксис

```actionscript
Async.wrap(fn:Function[, captures:String]):Function
```

## Параметры

- `fn` — Сценарная функция AVM1 с числом формальных параметров до восьми.
- `captures` — Описание захватов, которое компилятор подставляет для `asinc function`. Для функции без захватов этот параметр можно опустить.

## Результат и ошибки

Возвращает функцию без запуска потока. Вызов обёртки запускает задачу и возвращает её [AsyncTask](AsyncTask.md). Передайте число аргументов, объявленное функцией. Неверное или неподдерживаемое тело даёт ошибку при подготовке обёртки.

## Доступность

Расширение FlashVM для AS1/AS2. Парный плеер подключает `Async`. При встраивании хост вызывает `fvm_async_install` и обслуживает очередь таймеров владельца.

## Пример

Поток запускается при `twice(21)`. Колбэк владельца выводит `42`.

```actionscript
var twice = Async.wrap(function(value) {
    return value * 2;
});
var task = twice(21);
task.onDone(function(result) {
    trace(result.value);
});
```

[Async.run](Async.run.md) · [Async.block](Async.block.md) · [Руководство по реализации](../../../flashVM/doc/ASINC_TASK.ru.md) · [Реализация](../../../flashVM/src/standard/async_tasks.cpp)
