# DisplayObjectContainer.getChildByName

[English](getChildByName.md) · [Список отображения](README.ru.md)

```actionscript
getChildByName(name:String):DisplayObject
```

Ищет непосредственного потомка по имени, начиная с нулевого индекса. При отсутствии совпадения возвращает `null`. При дубликатах имени используется текущий порядок отрисовки.

```actionscript
var panel:DisplayObject = left.getChildByName("twin");
```

[Связанный метод](getChildAt.ru.md) · [Реализация](../../src/avm2/display_list.cpp)
