# SharedObject

[English](../en/SharedObject.md)

Хранит именованную запись в локальной области ролика. Меняйте поля data и вызывайте flush для немедленного сохранения.

## Синтаксис

```actionscript
SharedObject
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM поддерживает локальные записи в SWF 6–8. Для сохранения между запусками нужно хранилище хоста, в плеере оно привязано к профилю.

## Пример

```actionscript
var prefs = SharedObject.getLocal("help-demo");
if (prefs) { prefs.data.volume = 60; trace(prefs.flush()); }
```

## См. также

[SharedObject.getLocal](SharedObject.getLocal.md) · [SharedObject.flush](SharedObject.flush.md) · [SharedObject.getSize](SharedObject.getSize.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_SHARED_OBJECT.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/SharedObject.html)
