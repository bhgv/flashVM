# SharedObject.clear

[English](../en/SharedObject.clear.md)

Удаляет запись из хранилища и заменяет data пустым объектом. Уже сохранённые ссылки на прежние данные после этого независимы.

## Синтаксис

```actionscript
clear():Void
```

## Доступность

- Классический Flash Player 7–8 в диапазоне справочника AVM1.
- FlashVM поддерживает локальные записи в SWF 6–8. Для сохранения между запусками нужно хранилище хоста, в плеере оно привязано к профилю.

## Пример

```actionscript
var temporary = SharedObject.getLocal("help-demo-temporary");
if (temporary) { temporary.clear(); }
```

## См. также

[SharedObject](SharedObject.md) · [SharedObject.getLocal](SharedObject.getLocal.md) · [SharedObject.flush](SharedObject.flush.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_SHARED_OBJECT.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/SharedObject.html#clear%28%29)
