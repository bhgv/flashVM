# Matrix.concat

[Русский](concat.ru.md) · [AVM2 display](README.md)

```actionscript
concat(other:Matrix):void
```

Compose the current transform with `other`, applying `other` second. Update the receiver in place. The operation reads both matrices before updating, so `m.concat(m)` is supported. A value that is not a Matrix raises `TypeError`.

```actionscript
m.concat(m);
```

[Related API](Matrix.md) · [Implementation](../../src/avm2/matrix.cpp)
