# Matrix.clone

[Русский](clone.ru.md) · [AVM2 display](README.md)

```actionscript
clone():Matrix
```

Return a new `Matrix` with copies of all six coefficients. The returned object and the receiver can be modified independently.

```actionscript
var copy:Matrix = m.clone();
```

[Related API](Matrix.md) · [Implementation](../../src/avm2/matrix.cpp)
