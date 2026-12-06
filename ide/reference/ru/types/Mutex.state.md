# Mutex.state

[English](../../en/types/Mutex.state.md)

Прочитать снимок состояния владения мьютексом.

## Синтаксис

```actionscript
guard.state:Number
```

## Результат и ошибки

Проперти только для чтения имеет значение `1` у занятого и `0` у свободного мьютекса. Действуют те же правила наблюдения и закрытия, что у [touch](Mutex.touch.md).

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

[Mutex.origin](Mutex.origin.md) · [Mutex.touch](Mutex.touch.md) · [Руководство по реализации](../../../../flashVM/doc/MUTEX_CHANNEL_DEBUG.ru.md) · [Реализация](../../../../flashVM/src/capi/extensions_c.cpp)
