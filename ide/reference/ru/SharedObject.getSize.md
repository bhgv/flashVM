# SharedObject.getSize

[English](../en/SharedObject.getSize.md)

Измеряет размер закодированной текущей записи в байтах. Используйте перед flush или для проверки роста записи.

## Синтаксис

```actionscript
getSize():Number
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM поддерживает локальные записи в SWF 6–8. Для сохранения между запусками нужно хранилище хоста, в плеере оно привязано к профилю.

## Пример

```actionscript
var prefs = SharedObject.getLocal("help-demo");
if (prefs) { prefs.data.volume = 60; trace(prefs.getSize()); }
```

## См. также

[SharedObject](SharedObject.md) · [SharedObject.flush](SharedObject.flush.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_SHARED_OBJECT.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/SharedObject.html#getSize%28%29)
