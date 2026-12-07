# Button.cacheAsBitmap

[English](../en/Button.cacheAsBitmap.md)

Запрашивает повторное использование растрового изображения кнопки. При активном поддерживаемом фильтре getter может вернуть true независимо от флага скрипта.

## Синтаксис

```actionscript
cacheAsBitmap:Boolean
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- FlashVM предоставляет прототип кнопкам из SWF 6–8. SWF 8 добавляет фильтры и смешивание. Плеер в связке с DisVM использует тот же движок отображения.

## Пример

Разместите на корневой шкале созданную в редакторе кнопку с именем actionButton. Примеры используют этот экземпляр.

```actionscript
var button = _root.actionButton;
button.cacheAsBitmap = true;
trace(button.cacheAsBitmap);
```

## См. также

[Button](Button.md) · [Button.filters](Button.filters.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Button.html#cacheAsBitmap)
