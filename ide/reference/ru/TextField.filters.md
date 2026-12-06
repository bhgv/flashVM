# TextField.filters

[English](../en/TextField.filters.md)

Читает или заменяет растровые эффекты поля в SWF 8.

## Синтаксис

```actionscript
field.filters:Array
```

## Результат и ошибки

Присвойте массив поддерживаемых фильтров в порядке применения. Параметры текущих эффектов копируются. Пустой массив снимает фильтры. Для отрисовки нужны шрифт и растеризатор.

## Доступность

Классический Flash Player 8+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Создайте поле в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `0`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.filters = [];
var effects = field.filters;
trace(effects.length);
```

[Виды фильтров](flash.filters.md) · [TextField](TextField.md) · [MovieClip.filters](MovieClip.filters.md) · [TextField.textColor](TextField.textColor.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L3002) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#filters)
