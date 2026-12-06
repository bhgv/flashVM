# Mutex.reset

[English](../../en/types/Mutex.reset.md)

Освободить мьютекс из контекста, который его захватил.

## Синтаксис

```actionscript
guard.reset():Boolean
```

## Результат и ошибки

Возвращает `true` после освобождения. После этого ожидающий контекст может захватить мьютекс. Попытка освободить мьютекс другого контекста, свободный или закрытый мьютекс даёт ошибку.

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

## Пример

Владелец мьютекса выводит `true` при освобождении.

```actionscript
var guard = mutex.new();
guard.set();
trace(guard.reset());
guard.close();
```

[Mutex.set](Mutex.set.md) · [Mutex.close](Mutex.close.md) · [Руководство по реализации](../../../../flashVM/doc/MUTEX_CHANNEL_DEBUG.ru.md) · [Реализация](../../../../flashVM/src/capi/extensions_c.cpp)
