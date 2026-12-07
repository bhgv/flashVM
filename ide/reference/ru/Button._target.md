# Button._target

[English](../en/Button._target.md)

Читает путь к кнопке. Удобно различать экземпляры на разных шкалах времени в Trace.

## Синтаксис

```actionscript
_target:String
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет прототип кнопкам из SWF 6–8. SWF 8 добавляет фильтры и смешивание. Плеер в связке с DisVM использует тот же движок отображения.

## Пример

Разместите на корневой шкале созданную в редакторе кнопку с именем actionButton. Примеры используют этот экземпляр.

```actionscript
var button = _root.actionButton;
trace(button._target);
```

## См. также

[Button](Button.md) · [Button._parent](Button._parent.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/SWF_BUTTON_GRID.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Button.html#_target)
