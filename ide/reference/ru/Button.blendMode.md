# Button.blendMode

[English](../en/Button.blendMode.md)

Задаёт сочетание пикселей кнопки с уже нарисованными. FlashVM принимает имя режима или числовой код и возвращает имя.

## Синтаксис

```actionscript
blendMode:Object
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- FlashVM предоставляет прототип кнопкам из SWF 6–8. SWF 8 добавляет фильтры и смешивание. Плеер в связке с DisVM использует тот же движок отображения.

## Пример

Разместите на корневой шкале созданную в редакторе кнопку с именем actionButton. Примеры используют этот экземпляр.

```actionscript
var button = _root.actionButton;
button.blendMode = "multiply";
trace(button.blendMode);
```

## См. также

[Button](Button.md) · [Button.filters](Button.filters.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/SWF_BUTTON_GRID.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Button.html#blendMode)
