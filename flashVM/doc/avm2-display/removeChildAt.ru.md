# DisplayObjectContainer.removeChildAt

[English](removeChildAt.md) · [Сцена AVM2](README.ru.md)

```actionscript
removeChildAt(index:int):DisplayObject
```

Отсоединяет и возвращает непосредственного потомка по индексу `index` с отсчётом от нуля. Его `parent` становится `null`. Ссылки из скрипта по-прежнему действуют, относительный порядок остальных детей сохраняется. За пределами `0 <= index < numChildren` возникает `RangeError` № 2006 до удаления.

```actionscript
var removed:DisplayObject = group.removeChildAt(0);
```

[Родственный метод](getChildAt.ru.md) · [Реализация](../../src/avm2/display.cpp)
