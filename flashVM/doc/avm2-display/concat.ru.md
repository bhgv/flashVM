# Matrix.concat

[English](concat.md) · [Сцена AVM2](README.ru.md)

```actionscript
concat(other:Matrix):void
```

Составляет матрицы так, что `other` применяется второй. Результат сохраняется в исходной матрице. Обе матрицы читаются до записи, поэтому допустимо `m.concat(m)`. Для значения другого типа возникает `TypeError`.

```actionscript
m.concat(m);
```

[Связанный метод](Matrix.ru.md) · [Реализация](../../src/avm2/matrix.cpp)
