# Graphics.drawEllipse

[Русский](drawEllipse.ru.md) · [AVM2 display](README.md)

```actionscript
drawEllipse(x:Number, y:Number, width:Number, height:Number):void
```

Append an ellipse inside the rectangle from `(x, y)` to `(x + width, y + height)`. All values are local pixels. The center is the midpoint of the rectangle and the half-axes use the magnitudes of its dimensions.

See the [display overview](README.md) for coordinate limits.

```actionscript
pen.drawEllipse(41, 28, 12, 10);
```

[Related API](drawCircle.md) · [Implementation](../../src/avm2/graphics_shapes.cpp)
