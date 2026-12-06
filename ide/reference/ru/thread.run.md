# thread.run

[English](../en/thread.run.md)

Запустить именованную функцию ActionScript в отдельном системном потоке с собственным контекстом VM.

## Синтаксис

```actionscript
thread.run(functionName:String, [input:Object], [sharedChannel:Channel]):Thread
```

## Параметры

- `functionName` — Точное имя зарегистрированной функции ActionScript.
- `input` — Необязательное сериализуемое значение для функции. При пропуске передаётся `undefined`. Поток получает снимок графа с сохранением поддерживаемых ссылок и циклов.
- `sharedChannel` — Необязательный нативный [Channel](types/Channel.md), доступный потоку как `sharedChannel`. Для работы без общего канала опустите аргумент.

## Результат и ошибки

Возвращает активный [Thread](types/Thread.md). У потока собственная куча и копии определений именованных функций. Неверные аргументы, отсутствие функции, ошибка копирования или исключительное монтирование препятствуют запуску. [Join](types/Thread.join.md) возвращает результат и передаёт ошибку выполнения.

## Доступность

Расширение FlashVM для локального контекста с `fvm_extensions_install` без исключительного монтирования в корне. Для парного ролика со смонтированной VFS используйте [Async.run](Async.run.md) или `asinc`.

## Пример

В локальном плеере владелец выведет `42` после завершения потока.

```actionscript
function twice(value) {
    return value * 2;
}
var work = thread.run("twice", 21);
trace(work.join());
```

[Руководство](../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.ru.md)
