# Mouse.show

[English](../en/Mouse.show.md)

Запрашивает отображение курсора в текущем контексте ввода.

## Синтаксис

```actionscript
show():Number
```

## Результат и поведение

Возвращает предыдущий режим видимости числом 0 или 1. Новый режим применяет хост к своему курсору.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Реализация появилась во FlashVM 0.609. Доступно при установленном объекте Mouse. Desktop применяет запрос к своему курсору.

## Пример

```actionscript
var previous = Mouse.show();
trace(previous);
Mouse.hide();
```

## См. также

[Mouse](Mouse.md) · [Mouse.hide](Mouse.hide.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/MOUSE.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Mouse.html#show%28%29)
