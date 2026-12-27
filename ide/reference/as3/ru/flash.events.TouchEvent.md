# flash.events.TouchEvent

[English](../en/flash.events.TouchEvent.md)

FP10.1/SWF10: событие отдельного контакта. Выбор профиля должен быть явным; AUTO сохраняет FP10.0. Хост передаёт фазы и ID через C API. Физические датчики, автоматические жесты, hover и Multitouch.inputMode пока не реализованы.

## Конструктор

```actionscript
new TouchEvent(type:String, bubbles:Boolean = true,
               cancelable:Boolean = false, touchPointID:int = 0,
               isPrimaryTouchPoint:Boolean = false, localX:Number = NaN,
               localY:Number = NaN, sizeX:Number = NaN, sizeY:Number = NaN,
               pressure:Number = NaN, relatedObject:InteractiveObject = null,
               ctrlKey:Boolean = false, altKey:Boolean = false,
               shiftKey:Boolean = false)
```

Знаковый ID различает контакты; локальные координаты измеряются в пикселях, неизвестные размеры и давление обозначаются NaN. clone сохраняет поля независимым снимком, связанный объект остаётся общей ссылкой. Стадия доступна в stageX/stageY только для чтения.

## Члены

- [TOUCH_BEGIN](flash.events.TouchEvent.TOUCH_BEGIN.md)
- [TOUCH_END](flash.events.TouchEvent.TOUCH_END.md)
- [TOUCH_MOVE](flash.events.TouchEvent.TOUCH_MOVE.md)
- [TOUCH_TAP](flash.events.TouchEvent.TOUCH_TAP.md)
- [TOUCH_OVER](flash.events.TouchEvent.TOUCH_OVER.md)
- [TOUCH_OUT](flash.events.TouchEvent.TOUCH_OUT.md)
- [TOUCH_ROLL_OVER](flash.events.TouchEvent.TOUCH_ROLL_OVER.md)
- [TOUCH_ROLL_OUT](flash.events.TouchEvent.TOUCH_ROLL_OUT.md)
- [touchPointID](flash.events.TouchEvent.touchPointID.md)
- [isPrimaryTouchPoint](flash.events.TouchEvent.isPrimaryTouchPoint.md)
- [localX](flash.events.TouchEvent.localX.md)
- [localY](flash.events.TouchEvent.localY.md)
- [stageX](flash.events.TouchEvent.stageX.md)
- [stageY](flash.events.TouchEvent.stageY.md)
- [sizeX](flash.events.TouchEvent.sizeX.md)
- [sizeY](flash.events.TouchEvent.sizeY.md)
- [pressure](flash.events.TouchEvent.pressure.md)
- [relatedObject](flash.events.TouchEvent.relatedObject.md)
- [ctrlKey](flash.events.TouchEvent.ctrlKey.md)
- [altKey](flash.events.TouchEvent.altKey.md)
- [shiftKey](flash.events.TouchEvent.shiftKey.md)
- [commandKey](flash.events.TouchEvent.commandKey.md)
- [controlKey](flash.events.TouchEvent.controlKey.md)
- [isRelatedObjectInaccessible](flash.events.TouchEvent.isRelatedObjectInaccessible.md)
- [clone](flash.events.TouchEvent.clone.md)
- [toString](flash.events.TouchEvent.toString.md)
- [updateAfterEvent](flash.events.TouchEvent.updateAfterEvent.md)

## Пример

```actionscript
import flash.events.TouchEvent;

addEventListener(TouchEvent.TOUCH_BEGIN, function(event:TouchEvent):void {
    trace(event.touchPointID, event.stageX, event.stageY);
    event.updateAfterEvent();
});
```

[Подробный API](../../../../flashVM/doc/AVM2_TOUCH_EVENT.ru.md) · [Запускаемый урок](../../../../flashVM/examples/actionscript/swf10_touch/README.ru.md)
