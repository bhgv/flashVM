# DisplayObjectContainer.getChildIndex

[English](getChildIndex.md) · [Сцена AVM2](README.ru.md)

```actionscript
getChildIndex(child:DisplayObject):int
```

Возвращает индекс непосредственного потомка `child` с отсчётом от нуля. Для объекта вне контейнера или во вложенном контейнере возникает `ArgumentError` № 2025. Список детей сохраняется.

```actionscript
var index:int = group.getChildIndex(circle);
```

[Родственный метод](getChildAt.ru.md) · [Реализация](../../src/avm2/display.cpp)
