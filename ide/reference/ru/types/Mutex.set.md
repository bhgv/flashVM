# Mutex.set

[English](../../en/types/Mutex.set.md)

Захватить мьютекс для выполняющегося контекста VM.

## Синтаксис

```actionscript
guard.set():Boolean
```

## Результат и ошибки

Возвращает `true` после захвата. Если локальный мьютекс занят другим контекстом, вызов кооперативно ждёт. Повторный захват в том же контексте, закрытый мьютекс или отмена ожидания дают ошибку. Удерживайте мьютекс на время критической секции, затем вызовите [reset](Mutex.reset.md).

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

## Пример

Локальный захват свободного мьютекса выводит `true`.

```actionscript
var guard = new Mutex();
trace(guard.set());
guard.reset();
guard.close();
```

[Mutex.reset](Mutex.reset.md) · [Mutex.touch](Mutex.touch.md) · [Руководство по реализации](../../../../flashVM/doc/MUTEX_CHANNEL_DEBUG.ru.md) · [Реализация](../../../../flashVM/src/capi/extensions_c.cpp)
