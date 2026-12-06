# thread.join

[English](../en/thread.join.md)

Дождаться одного или нескольких разных потоков именованных функций и получить их результаты.

## Синтаксис

```actionscript
thread.join(first:Thread[, ...others]):Object
```

## Параметры

- `first` — Один действительный объект [Thread](types/Thread.md) вызывающего контекста.
- `...others` — Дополнительные разные объекты потоков. Все проверяются до первого ожидания.

## Результат и ошибки

С одним аргументом возвращает результат этого потока. С несколькими — индексированный объект в порядке аргументов с нулевого индекса. Ожидание запускает приостановленный поток. Ошибка потока передаётся после ожидания остальных. Нельзя ожидать самого себя или передать один объект дважды.

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

## Пример

Запустите в локальном хосте FlashVM. После завершения обоих потоков будет выведено `42`.

```actionscript
function twice(value) {
    return value * 2;
}
var first = thread.run("twice", 10);
var second = thread.run("twice", 11);
var results = thread.join(first, second);
trace(results[0] + results[1]);
```

[Thread.join](types/Thread.join.md) · [thread.run](thread.run.md) · [Руководство по реализации](../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.ru.md) · [Реализация](../../../flashVM/src/capi/extensions_c.cpp)
