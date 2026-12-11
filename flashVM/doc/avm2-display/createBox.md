# Matrix.createBox

[Русский](createBox.ru.md) · [AVM2 display](README.md)

```actionscript
createBox(scaleX:Number, scaleY:Number, rotation:Number = 0,
          tx:Number = 0, ty:Number = 0):void
```

Replace the matrix. Rotate by `rotation` radians, apply the horizontal and vertical multipliers `scaleX` and `scaleY`, then translate by `(tx, ty)` local pixels. The previous coefficients are discarded.

```actionscript
m.createBox(2, 3, 0, 5, 7);
```

[Related API](createGradientBox.md) · [Implementation](../../src/avm2/matrix.cpp)
