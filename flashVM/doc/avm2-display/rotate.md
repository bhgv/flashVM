# Matrix.rotate

[Русский](rotate.ru.md) · [AVM2 display](README.md)

```actionscript
rotate(angle:Number):void
```

Apply a rotation of `angle` radians after the current mapping. This rotates the translation vector along with the linear part.

```actionscript
m.rotate(Math.PI / 2);
```

[Related API](createBox.md) · [Implementation](../../src/avm2/matrix.cpp)
