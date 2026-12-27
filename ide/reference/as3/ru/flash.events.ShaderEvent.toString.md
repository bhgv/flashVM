# flash.events.ShaderEvent.toString

[English](../en/flash.events.ShaderEvent.toString.md) · [ShaderEvent](flash.events.ShaderEvent.md)

`toString():String` не принимает аргументов. Общий форматтер Event выводит тип, флаги, фазу и ссылки bitmapData, byteArray и vector.

```actionscript
import flash.events.ShaderEvent;
var event:ShaderEvent = new ShaderEvent(ShaderEvent.COMPLETE);
trace(event.toString());
```

[Подробная справка](../../../../flashVM/doc/AVM2_SWF10_SHADER_EVENT.ru.md)
