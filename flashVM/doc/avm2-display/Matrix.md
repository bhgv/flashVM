# flash.geom.Matrix

[Русский](Matrix.ru.md) · [AVM2 display](README.md)

```actionscript
new Matrix(a:Number = 1, b:Number = 0, c:Number = 0,
           d:Number = 1, tx:Number = 0, ty:Number = 0)
```

Create an independent Matrix. The six public fields are mutable `Number` values. It maps `(x, y)` to `(a*x + c*y + tx, b*x + d*y + ty)`. `tx` and `ty` are local pixel offsets. Supplying no arguments creates the identity matrix.

The class works in the interpreter and JIT. Values belong to the movie context. A wrong constructor or method argument count raises `ArgumentError` #1063. Operations are synchronous.

```actionscript
var m:Matrix = new Matrix();
```

[Related API](createGradientBox.md) · [Implementation](../../src/avm2/matrix.cpp)
