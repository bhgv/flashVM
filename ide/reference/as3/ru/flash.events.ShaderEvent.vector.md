# flash.events.ShaderEvent.vector

[English](../en/flash.events.ShaderEvent.vector.md) · [ShaderEvent](flash.events.ShaderEvent.md)

Свойство чтения/записи `vector:Vector.<Number>`, по умолчанию null. Удерживается именно числовой тип Vector. Динамическое присваивание Vector.<int> выдаёт TypeError #1034; прежняя ссылка сохраняется. Клоны разделяют элементы до замены ссылки.

```actionscript
import flash.events.ShaderEvent;
var event:ShaderEvent = new ShaderEvent(ShaderEvent.COMPLETE);
event.vector = new Vector.<Number>(1);
event.vector[0] = 2.5;
trace(event.vector[0]); // 2.5
```

[Подробная справка](../../../../flashVM/doc/AVM2_SWF10_SHADER_EVENT.ru.md)
