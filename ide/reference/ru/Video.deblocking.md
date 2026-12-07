# Video.deblocking

[English](../en/Video.deblocking.md)

Запрашивает режим сглаживания границ блоков декодера. FlashVM принимает 0–7. Путь FFmpeg отключает петлевой фильтр в режиме 1 и использует настройки кодека в остальных режимах.

## Синтаксис

```actionscript
deblocking:Number
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- Доступно во FlashVM после инициализации прототипа при размещении Video.

## Пример

Разместите Video с именем screen на шкале времени.

```actionscript
screen.deblocking = 1;
trace(screen.deblocking);
```

## См. также

[Video.smoothing](Video.smoothing.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_VIDEO.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Video.html#deblocking)
