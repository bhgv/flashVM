# flash.net.FileReference.addListener

[English](../en/flash.net.FileReference.addListener.md)

Регистрирует объект для получения событий экземпляра. Установите нужные свойства-обработчики до начала операции.

## Синтаксис

```actionscript
addListener(listener:Object):Boolean
```

## Параметры

- `listener` — Объект с обработчиками событий экземпляра.

## Результат и поведение

Возвращает признак принятия регистрации. Для снятия подписки сохраните тот же объект.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- FlashVM использует рассылку внутри контекста. События поставляет хост диалога или передачи.

## Пример

```actionscript
var file = new flash.net.FileReference();
var listener = new Object();
listener.onSelect = function(value) { trace(value); };
trace(file.addListener(listener));
```

## См. также

[flash.net.FileReference](flash.net.FileReference.md) · [flash.net.FileReference.removeListener](flash.net.FileReference.removeListener.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_HOST_SERVICES.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReference.html#addListener%28%29)
