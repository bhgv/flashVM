# Управление stencil Context3D (FP11.0 / SWF13)

[English](AVM2_CONTEXT3D_STENCIL.md) · [Общий C API](GRAPHICS_STENCIL.ru.md) ·
[Туториал настоящего SWF](../examples/actionscript/swf13_stage3d_draw/README.ru.md)

```actionscript
context.setStencilActions(triangleFace:String = "frontAndBack",
    compareMode:String = "always", actionOnBothPass:String = "keep",
    actionOnDepthFail:String = "keep",
    actionOnDepthPassStencilFail:String = "keep"):void
context.setStencilReferenceValue(referenceValue:uint,
    readMask:uint = 255, writeMask:uint = 255):void
```

Требуется живой настроенный контекст с D24S8. Точные строки front, back и
frontAndBack выбирают независимые правила граней; none и неизвестные строки
отклоняются. Context3DCompareMode общий с глубиной. Context3DStencilAction
содержит read-only строки KEEP, ZERO, SET, INVERT, INCREMENT_SATURATE,
DECREMENT_SATURATE, INCREMENT_WRAP, DECREMENT_WRAP. Класс не инстанцируется.
Необязательные аргументы имеют указанные defaults; reference/маски используют
младшие восемь бит аргументов uint. Один reference не включает действия.
Неизвестные селекторы и неверная арность отклоняются до изменения состояния.

Интерпретатор и JIT вызывают один C API после приведения удерживаемых аргументов.
В эталонном растере отказ stencil имеет приоритет над отказом глубины,
discard запрещает все записи. Четвёртое событие исходного тестового фильма
проверяет masked SET, инкремент при отказе глубины, откат неверного draw,
необязательные аргументы, GC и чтение настоящих RGBA8/D24S8. Исторический
обход, значения масок и ID ошибок ещё не сверены с Adobe.
