# Mutex.touch

[English](../../en/types/Mutex.touch.md)

Проверить, захвачен ли мьютекс сейчас.

## Синтаксис

```actionscript
guard.touch():Boolean
```

## Результат и ошибки

Возвращает `true`, если контекст удерживает мьютекс, и `false`, если он свободен. Локальная проверка не захватывает его. Состояние может сразу измениться. Закрытый мьютекс даёт ошибку.

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

## Пример

Свободный мьютекс возвращает `false`.

```actionscript
var guard = mutex.new();
trace(guard.touch());
guard.close();
```

[Mutex.state](Mutex.state.md) · [Mutex.set](Mutex.set.md) · [Руководство по реализации](../../../../flashVM/doc/MUTEX_CHANNEL_DEBUG.ru.md) · [Реализация](../../../../flashVM/src/capi/extensions_c.cpp)
