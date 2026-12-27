# flash.events.ShaderEvent

[English](../en/flash.events.ShaderEvent.md)

Подкласс Event из SWF 10 с тремя ссылками на результаты шейдера. Доступны создание, клонирование, чтение/запись, обычная доставка и GC. Автоматическое завершение ShaderJob не реализовано.

## Конструктор

```actionscript
new ShaderEvent(type:String, bubbles:Boolean = false,
                cancelable:Boolean = false, bitmap:BitmapData = null,
                array:ByteArray = null, vector:Vector.<Number> = null)
```

- type — обязательный тип события, обычно COMPLETE.
- bubbles и cancelable задают распространение и возможность отмены.
- bitmap, array, vector — управляемые ссылки с исходным null. Не копируются.

## Члены

- [COMPLETE](flash.events.ShaderEvent.COMPLETE.md)
- [bitmapData](flash.events.ShaderEvent.bitmapData.md)
- [byteArray](flash.events.ShaderEvent.byteArray.md)
- [vector](flash.events.ShaderEvent.vector.md)
- [clone](flash.events.ShaderEvent.clone.md)
- [toString](flash.events.ShaderEvent.toString.md)

[Подробная справка](../../../../flashVM/doc/AVM2_SWF10_SHADER_EVENT.ru.md) · [Исполняемый туториал](../../../../flashVM/examples/actionscript/swf10_shader_event/README.ru.md)
