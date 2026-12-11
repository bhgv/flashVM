# Graphics.beginFill

[English](beginFill.md) · [Сцена AVM2](README.ru.md)

```actionscript
beginFill(color:uint, alpha:Number = 1):void
```

Младшие 24 бита `color` задают RGB следующих контуров. Непрозрачность `alpha` ограничивается диапазоном от 0 до 1. Нарисованные контуры сохраняют свои стили.

```actionscript
pen.beginFill(0x0000cc, 0.5);
```

[Родственный метод](endFill.ru.md) · [Реализация](../../src/avm2/graphics.cpp)
