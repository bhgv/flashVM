# Context3D.setRenderToBackBuffer

[English](AVM2_CONTEXT3D_SET_RENDER_TO_BACK_BUFFER.md) · [Выбор текстуры](AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.ru.md) · [Нативная область](GRAPHICS_RENDER_TARGET.ru.md)

```actionscript
context.setRenderToBackBuffer():void
```

FP11.0 / SWF13. Без аргументов. В потоке владельца живого настроенного Context3D завершить выбранную область текстуры и вернуться к сохранённому backbuffer. Временная D24S8 и пробы цвета освобождаются, сильная управляемая ссылка цели и флаг первой очистки снимаются; цвет текстуры остаётся доступен для выборки. Эталонная область восстанавливает pipeline/stencil и размеры back. Программы, буферы, константы и слоты выборки не меняются. Операция ничего не выводит и не очищает; повторный вызов для настроенного back допустим. Потеря/отсутствие настройки устройства и неверное число аргументов отклоняются. Не требует блокирования или повторного входа в гостя. Отказ сохраняет прежнюю область.

```actionscript
context.setRenderToBackBuffer();
context.setTextureAt(0, result);
```

Второй вызов предполагает живую result того же контекста. Выбрать совместимый шейдер, рисовать и вывести back. См. [полный туториал](../examples/actionscript/swf13_stage3d_draw/README.ru.md), [нативный возврат](FVM_GRAPHICS_DEVICE_SET_RENDER_BACK.ru.md) и [общий адаптер AS3](../src/avm2/stage3d_render_target.cpp). Эталон восстанавливает состояние back, не обещая точную историческую семантику глобального состояния.
