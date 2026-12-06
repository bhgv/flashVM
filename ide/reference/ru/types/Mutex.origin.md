# Mutex.origin

[English](../../en/types/Mutex.origin.md)

Узнать происхождение нативного ресурса синхронизации.

## Синтаксис

```actionscript
guard.origin:Object
```

## Результат и ошибки

Свойство только для чтения. Локальный создатель видит строку `"this"`. Другой локальный контекст получает числовой ID создателя из [thread.id()](../thread.id.md). Удалённая оболочка сообщает адрес ресурса, если привязка его передала.

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

[Mutex.state](Mutex.state.md) · [mutex.list](../mutex.list.md) · [Реализация](../../../../flashVM/src/capi/extensions_c.cpp)
