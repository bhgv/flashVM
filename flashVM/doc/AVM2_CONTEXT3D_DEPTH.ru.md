# Глубина Context3D и очистка поверхностей (FP11.0 / SWF13)

[English](AVM2_CONTEXT3D_DEPTH.md) · [C ABI](GRAPHICS_DEPTH.ru.md) ·
[Фильм из исходников](../examples/actionscript/swf13_stage3d_draw/README.ru.md)

```actionscript
context.configureBackBuffer(width:int, height:int, antiAlias:int,
                            enableDepthAndStencil:Boolean = true):void
context.setDepthTest(depthMask:Boolean, passCompareMode:String):void
context.clear(red:Number=0, green:Number=0, blue:Number=0, alpha:Number=1,
              depth:Number=1, stencil:uint=0, mask:uint=0xffffffff):void
```

При [antiAlias=0, 2 или 4](AVM2_CONTEXT3D_CONFIGURE_BACK_BUFFER.ru.md) и
enableDepthAndStencil=true (также по умолчанию) выделяется реальная общая
D24S8 back, независимо на каждую пробу. False отключает её. Настройка ограничена бюджетом
устройства; отказ сохраняет прежние поверхности.
Прочие настройки описаны в [Stage3D](AVM2_STAGE3D.ru.md).

setDepthTest включает сравнение и независимо выбирает запись глубины.
Context3DCompareMode предоставляет NEVER, LESS, EQUAL, LESS_EQUAL, GREATER,
NOT_EQUAL, GREATER_EQUAL, ALWAYS; неизвестная строка отклоняется.
Context3DClearMask предоставляет COLOR=1, DEPTH=2, STENCIL=4, ALL=7.
Младшие три бита маски выбирают поверхности; отсутствующие необязательные
плоскости игнорируются этим гостевым адаптером. Выбранная глубина конечна
в [0,1]; stencil использует младшие восемь бит. По умолчанию глубина 1,
stencil 0, все биты. Clear независим от маски pipeline и состояния draw.
Настройка и очистка учитывают байты в бюджете исполнения до изменений.

Интерпретатор и JIT используют один C API. Хранение и очистка stencil ещё
дополнены [stencil tests/actions](AVM2_CONTEXT3D_STENCIL.ru.md); 2x/4x CPU backbuffer MSAA и ограниченная выборка текстур поддержаны.
Multisample RTT, GPU и независимое сравнение растера Adobe остаются открытыми.
