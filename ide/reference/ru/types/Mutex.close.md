# Mutex.close

[English](../../en/types/Mutex.close.md)

Закрыть мьютекс после завершения работы его участников.

## Синтаксис

```actionscript
guard.close():Void
```

## Результат и ошибки

Возвращает `undefined`. Закрытие локального мьютекса закрывает общий ресурс и снимает текущее владение. Это видно во всех оболочках. После успешного закрытия повтор безопасен. Закрывайте после завершения защищённой работы. Если мьютекс ещё нужен другим участникам, освободите его через [reset](Mutex.reset.md).

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

## Пример

Оба закрытия локального мьютекса проходят успешно.

```actionscript
var guard = new Mutex();
guard.close();
guard.close();
```

[Mutex.reset](Mutex.reset.md) · [Mutex](Mutex.md) · [Руководство по реализации](../../../../flashVM/doc/MUTEX_CHANNEL_DEBUG.ru.md) · [Реализация](../../../../flashVM/src/capi/extensions_c.cpp)
