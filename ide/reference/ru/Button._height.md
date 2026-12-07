# Button._height

[English](../en/Button._height.md)

Читает или задаёт высоту отрисовки в пикселях. Присваивание меняет вертикальный масштаб.

## Синтаксис

```actionscript
_height:Number
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет прототип кнопкам из SWF 6–8. SWF 8 добавляет фильтры и смешивание. Плеер в связке с DisVM использует тот же движок отображения.

## Пример

Разместите на корневой шкале созданную в редакторе кнопку с именем actionButton. Примеры используют этот экземпляр.

```actionscript
var button = _root.actionButton;
button._height = 40;
trace(button._height);
```

## См. также

[Button](Button.md) · [Button._width](Button._width.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/SWF_BUTTON_GRID.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Button.html#_height)
