# flash.net.FileReferenceList.addListener

[English](../en/flash.net.FileReferenceList.addListener.md)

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
- FlashVM использует рассылку внутри контекста. События выбора поставляет многофайловый диалог хоста.

## Пример

```actionscript
var files = new flash.net.FileReferenceList();
var listener = new Object();
listener.onSelect = function(value) { trace(value); };
trace(files.addListener(listener));
```

## См. также

[flash.net.FileReferenceList](flash.net.FileReferenceList.md) · [flash.net.FileReferenceList.removeListener](flash.net.FileReferenceList.removeListener.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_HOST_SERVICES.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReferenceList.html#addListener%28%29)
