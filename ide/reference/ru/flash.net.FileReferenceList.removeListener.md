# flash.net.FileReferenceList.removeListener

[English](../en/flash.net.FileReferenceList.removeListener.md)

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
- FlashVM использует рассылку внутри контекста. События выбора поставляет многофайловый диалог хоста.

## Пример

```actionscript
var files = new flash.net.FileReferenceList();
var listener = new Object();
listener.onSelect = function(value) { trace(value); };
files.addListener(listener);
trace(files.removeListener(listener));
```

## См. также

[flash.net.FileReferenceList](flash.net.FileReferenceList.md) · [flash.net.FileReferenceList.addListener](flash.net.FileReferenceList.addListener.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_HOST_SERVICES.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReferenceList.html#removeListener%28%29)
