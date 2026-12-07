# Button

[English](../en/Button.md)

Представляет кнопку шкалы времени с состояниями Up, Over, Down и Hit. Геометрия Hit определяет приём ввода, видимые состояния задают оформление.

## Синтаксис

```actionscript
Button
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет прототип кнопкам из SWF 6–8. SWF 8 добавляет фильтры и смешивание. Плеер в связке с DisVM использует тот же движок отображения.

## Пример

Разместите на корневой шкале созданную в редакторе кнопку с именем actionButton. Примеры используют этот экземпляр.

```actionscript
var button = _root.actionButton;
button.onRelease = function() { trace("Selected"); };
```

## См. также

[Button.getDepth](Button.getDepth.md) · [Button.hitTest](Button.hitTest.md) · [Button.setMask](Button.setMask.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/SWF_BUTTON_GRID.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Button.html)
