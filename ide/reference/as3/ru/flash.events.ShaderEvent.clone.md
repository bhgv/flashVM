# flash.events.ShaderEvent.clone

[English](../en/flash.events.ShaderEvent.clone.md) · [ShaderEvent](flash.events.ShaderEvent.md)

`clone():Event` не принимает аргументов, возвращает новый ShaderEvent с независимыми полями и прежними типом, флагами и тремя управляемыми ссылками. Не копирует содержимое и не сохраняет цель доставки или состояние отмены.

```actionscript
import flash.events.ShaderEvent;
var event:ShaderEvent = new ShaderEvent(ShaderEvent.COMPLETE);
event.vector = new Vector.<Number>(1);
var copy:ShaderEvent = event.clone() as ShaderEvent;
trace(copy.vector === event.vector); // true
```

[Подробная справка](../../../../flashVM/doc/AVM2_SWF10_SHADER_EVENT.ru.md)
