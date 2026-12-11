# Graphics.clear

[English](clear.md) · [Сцена AVM2](README.ru.md)

```actionscript
clear():void
```

Удаляет контуры данного объекта `Graphics`, возвращает перо в `(0, 0)` и выключает заливку и обводку. Владелец и его дочерние объекты остаются на сцене.

```actionscript
pen.clear();
```

[Родственный метод](beginFill.ru.md) · [Реализация](../../src/avm2/graphics.cpp)
