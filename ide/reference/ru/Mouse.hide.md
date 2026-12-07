# Mouse.hide

[English](../en/Mouse.hide.md)

Запрашивает скрытие курсора в текущем контексте ввода.

## Синтаксис

```actionscript
hide():Number
```

## Результат и поведение

Возвращает предыдущий режим видимости числом 0 или 1. Новый режим применяет хост к своему курсору.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Реализация появилась во FlashVM 0.609. Доступно при установленном объекте Mouse. Desktop применяет запрос к своему курсору.

## Пример

```actionscript
var previous = Mouse.hide();
trace(previous);
Mouse.show();
```

## См. также

[Mouse](Mouse.md) · [Mouse.show](Mouse.show.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/MOUSE.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Mouse.html#hide%28%29)
