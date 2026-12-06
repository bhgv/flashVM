# Async.block

[English](../en/Async.block.md)

Запустить задачу без аргументов сразу при вызове. Эту операцию использует синтаксис `asinc { ... }`.

## Синтаксис

```actionscript
Async.block(fn:Function[, captures:String]):AsyncTask
```

## Параметры

- `fn` — Функция AVM1 для выполнения в отдельном контексте.
- `captures` — Описание захватов, формируемое компилятором для блока `asinc`. Для функции без лексических захватов его можно опустить.

## Результат и ошибки

Возвращает [AsyncTask](AsyncTask.md). Начатый блок может выполняться, даже если вызывающий отбросил результат. Ошибки аргументов или создания потока препятствуют запуску. Итоговое состояние проверяется через возвращённый объект задачи.

## Доступность

Расширение FlashVM для AS1/AS2. Парный плеер подключает `Async`. При встраивании хост вызывает `fvm_async_install` и обслуживает очередь таймеров владельца.

## Пример

По завершении блока колбэк владельца выведет `42`.

```actionscript
var task = Async.block(function() {
    return 42;
});
task.onDone(function(result) {
    trace(result.value);
});
```

[Async.wrap](Async.wrap.md) · [AsyncTask.poll](AsyncTask.poll.md) · [Руководство по реализации](../../../flashVM/doc/ASINC_TASK.ru.md) · [Реализация](../../../flashVM/src/standard/async_tasks.cpp)
