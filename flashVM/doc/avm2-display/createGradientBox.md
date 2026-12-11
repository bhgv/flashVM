# Matrix.createGradientBox

[Русский](createGradientBox.ru.md) · [AVM2 display](README.md)

```actionscript
createGradientBox(width:Number, height:Number, rotation:Number = 0,
                  tx:Number = 0, ty:Number = 0):void
```

Replace the six components with a gradient-box transform. Width and height are local pixels and scale the gradient's 1638.4-pixel span. `rotation` is in radians. The translation is `(tx + width/2, ty + height/2)`. A zero dimension gives a singular matrix which the paint methods reject.

```actionscript
m.createGradientBox(16, 8, 0, 6, 50);
```

[Related API](beginGradientFill.md) · [Implementation](../../src/avm2/matrix.cpp)
