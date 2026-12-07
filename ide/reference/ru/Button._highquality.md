# Button._highquality

[English](../en/Button._highquality.md)

Читает или меняет качество всей отрисовки в старом числовом формате. Для явного имени используйте _quality.

## Синтаксис

```actionscript
_highquality:Number
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет прототип кнопкам из SWF 6–8. SWF 8 добавляет фильтры и смешивание. Плеер в связке с DisVM использует тот же движок отображения.

## Пример

Разместите на корневой шкале созданную в редакторе кнопку с именем actionButton. Примеры используют этот экземпляр.

```actionscript
var button = _root.actionButton;
trace(button._highquality);
```

## См. также

[Button](Button.md) · [Button._quality](Button._quality.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/SWF_BUTTON_GRID.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Button.html#_highquality)
