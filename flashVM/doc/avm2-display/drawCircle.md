# Graphics.drawCircle

[Русский](drawCircle.ru.md) · [AVM2 display](README.md)

```actionscript
drawCircle(x:Number, y:Number, radius:Number):void
```

Append a circle centered at local pixel coordinates `(x, y)`. FlashVM uses the magnitude of `radius` in local pixels and represents the circle with eight quadratic arcs.

See the [display overview](README.md) for coordinate limits.

```actionscript
pen.drawCircle(8, 8, 6);
```

[Related API](drawEllipse.md) · [Implementation](../../src/avm2/graphics_shapes.cpp)
