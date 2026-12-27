# flash.events.ShaderEvent.bitmapData

[English](../en/flash.events.ShaderEvent.bitmapData.md) · [ShaderEvent](flash.events.ShaderEvent.md)

Свойство чтения/записи `bitmapData:BitmapData`, по умолчанию null. Событие и клоны удерживают ссылки, а не копии растра. Изменяйте или уничтожайте растр только с учётом других владельцев; присваивание null освобождает ссылку этого события.

```actionscript
import flash.events.ShaderEvent;
import flash.display.BitmapData;
var event:ShaderEvent = new ShaderEvent(ShaderEvent.COMPLETE);
event.bitmapData = new BitmapData(1, 1, false, 0x123456);
trace(event.bitmapData.width); // 1
```

[Подробная справка](../../../../flashVM/doc/AVM2_SWF10_SHADER_EVENT.ru.md)
