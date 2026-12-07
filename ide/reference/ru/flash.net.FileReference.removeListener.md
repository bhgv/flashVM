# flash.net.FileReference.removeListener

[English](../en/flash.net.FileReference.removeListener.md)

Удаляет объект из списка уведомлений экземпляра.

## Синтаксис

```actionscript
removeListener(listener:Object):Boolean
```

## Параметры

- `listener` — Тот же объект, который был передан в addListener.

## Результат и поведение

Возвращает true, если регистрация найдена и удалена.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- FlashVM использует рассылку внутри контекста. События поставляет хост диалога или передачи.

## Пример

```actionscript
var file = new flash.net.FileReference();
var listener = new Object();
listener.onSelect = function(value) { trace(value); };
file.addListener(listener);
trace(file.removeListener(listener));
```

## См. также

[flash.net.FileReference](flash.net.FileReference.md) · [flash.net.FileReference.addListener](flash.net.FileReference.addListener.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_HOST_SERVICES.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReference.html#removeListener%28%29)
