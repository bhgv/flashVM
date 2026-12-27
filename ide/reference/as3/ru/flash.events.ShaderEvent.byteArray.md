# flash.events.ShaderEvent.byteArray

[English](../en/flash.events.ShaderEvent.byteArray.md) · [ShaderEvent](flash.events.ShaderEvent.md)

Свойство чтения/записи `byteArray:ByteArray`, по умолчанию null. Клон разделяет буфер и курсор. Присваивание другого ByteArray меняет только ссылку текущего события. Перед чтением установите курсор, проверьте длину и порядок байтов.

```actionscript
import flash.events.ShaderEvent;
import flash.utils.ByteArray;
var event:ShaderEvent = new ShaderEvent(ShaderEvent.COMPLETE);
event.byteArray = new ByteArray();
event.byteArray.writeFloat(0.75);
event.byteArray.position = 0;
trace(event.byteArray.readFloat()); // 0.75
```

[Подробная справка](../../../../flashVM/doc/AVM2_SWF10_SHADER_EVENT.ru.md)
