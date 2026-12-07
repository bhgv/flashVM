# Mutex

[English](../../en/types/Mutex.md)

Оболочка блокировки, созданная `new Mutex()` или полученная как дескриптор. Текущий контекст может прочитать [state](Mutex.state.md) и [origin](Mutex.origin.md).

## Синтаксис

```actionscript
var guard = new Mutex();
```

## Результат и ошибки

Захватывайте через [set](Mutex.set.md), освобождайте владение через [reset](Mutex.reset.md), завершайте работу общего ресурса через [close](Mutex.close.md). Мьютексы нерекурсивны. Владелец освобождает мьютекс после критической секции, даже когда у других есть оболочки той же блокировки.

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

[Mutex.touch](Mutex.touch.md) · [thread.id](../thread.id.md) · [Руководство по реализации](../../../../flashVM/doc/MUTEX_CHANNEL_DEBUG.ru.md) · [Реализация](../../../../flashVM/src/capi/extensions_c.cpp)
