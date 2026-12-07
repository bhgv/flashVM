# Button._quality

[English](../en/Button._quality.md)

Читает или запрашивает общее качество отрисовки. FlashVM нормализует названия по правилам качества сцены.

## Синтаксис

```actionscript
_quality:String
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет прототип кнопкам из SWF 6–8. SWF 8 добавляет фильтры и смешивание. Плеер в связке с DisVM использует тот же движок отображения.

## Пример

Разместите на корневой шкале созданную в редакторе кнопку с именем actionButton. Примеры используют этот экземпляр.

```actionscript
var button = _root.actionButton;
button._quality = "HIGH";
trace(button._quality);
```

## См. также

[Button](Button.md) · [Button._highquality](Button._highquality.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/SWF_BUTTON_GRID.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Button.html#_quality)
