# Button.filters

[English](../en/Button.filters.md)

Задаёт массив поддерживаемых фильтров. FlashVM копирует принятые настройки и применяет их при отрисовке.

## Синтаксис

```actionscript
filters:Array
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- FlashVM предоставляет прототип кнопкам из SWF 6–8. SWF 8 добавляет фильтры и смешивание. Плеер в связке с DisVM использует тот же движок отображения.

## Пример

Разместите на корневой шкале созданную в редакторе кнопку с именем actionButton. Примеры используют этот экземпляр.

```actionscript
var button = _root.actionButton;
var blur = new flash.filters.BlurFilter(3, 3, 1);
button.filters = [blur];
trace(button.filters.length);
```

## См. также

[Button](Button.md) · [flash.filters.BlurFilter](flash.filters.BlurFilter.md) · [Button.cacheAsBitmap](Button.cacheAsBitmap.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Button.html#filters)
