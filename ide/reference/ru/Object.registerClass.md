# Object.registerClass

[English](../en/Object.registerClass.md)

Связывает идентификатор экспортированного символа MovieClip с конструктором. Следующее добавление символа может инициализировать экземпляр скриптом.

## Синтаксис

```actionscript
registerClass(name:String, theClass:Function):Boolean
```

## Параметры

- `name` — Идентификатор связи, заданный экспортированному символу.
- `theClass` — Конструктор или null для снятия регистрации.

## Результат и поведение

Возвращает признак успешной регистрации. Учёт регистра символов определяется версией загруженного ролика.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

Экспортируйте MovieClip из библиотеки с идентификатором Badge.

```actionscript
var initBadge = function() { this.caption = "Ready"; };
trace(Object.registerClass("Badge", initBadge));
var instance = _root.attachMovie("Badge", "badge", 1);
```

## См. также

[Object](Object.md) · [MovieClip.attachMovie](MovieClip.attachMovie.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/OBJECT_REGISTER_CLASS_CASE.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Object.html#registerClass%28%29)
