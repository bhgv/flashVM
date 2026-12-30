# Context3D stencil (FP11.0 / SWF13)

[English](AVM2_CONTEXT3D_STENCIL.md) · [C ABI](GRAPHICS_STENCIL.ru.md) · [AS3 tutorial](../examples/actionscript/swf13_stage3d_draw/README.ru.md)

```actionscript
context.setStencilActions(triangleFace:String="frontAndBack",
    compareMode:String="always", actionOnBothPass:String="keep",
    actionOnDepthFail:String="keep", actionOnDepthPassStencilFail:String="keep"):void
context.setStencilReferenceValue(referenceValue:uint, readMask:uint=255,
    writeMask:uint=255):void
```

Восемь констант Context3DStencilAction доступны только для чтения: KEEP, ZERO,
SET, INVERT, INCREMENT_SATURATE, DECREMENT_SATURATE, INCREMENT_WRAP, DECREMENT_WRAP.
Все пять аргументов actions необязательны; reference требует один аргумент,
маски по умолчанию 255. Явные аргументы приводятся по порядку до заимствования
живого устройства. Неверные строки и арность отклоняются без публикации.
Используются младшие восемь бит uint. Требуется настроенное D24S8. Оба метода
вызывают общее C API из интерпретатора и JIT. Состояние/операции stencil независимы
от маски цвета и culling; цвет и глубина записываются при обоих pass. Отказ глубины
выбирает depth_fail без сравнения stencil. Реальный GPU и Adobe не проверены. [AIR API](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/Context3D.html#setStencilActions()).

[Пример маски и выбор между GLES и CPU](STAGE3D_GLES.ru.md)
