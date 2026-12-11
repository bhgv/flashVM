# Graphics.lineTo

[Русский](lineTo.ru.md) · [AVM2 display](README.md)

```actionscript
lineTo(x:Number, y:Number):void
```

Append a straight segment from the pen to local pixel coordinates `(x, y)` and advance the pen there. The active fill and stroke determine the visible result.

See the [display overview](README.md) for coordinate limits.

```actionscript
pen.lineTo(24, 43);
```

[Related API](moveTo.md) · [Implementation](../../src/avm2/graphics.cpp)
