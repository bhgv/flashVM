// Copyright (c) 2026 bhgv
// EN: Independent contact IDs, typed data, clone and real scene delivery.
// RU: Независимые ID, типизированные данные, клон и доставка по сцене.
package
{
    import flash.display.MovieClip;
    import flash.display.Sprite;
    import flash.events.Event;
    import flash.events.MouseEvent;
    import flash.events.TouchEvent;
    import flash.utils.getDefinitionByName;
    import flash.utils.getQualifiedClassName;
    import flash.utils.getQualifiedSuperclassName;

    public final class TouchMovie extends MovieClip
    {
        private var a:Sprite;
        private var b:Sprite;

        public function TouchMovie()
        {
            super();
            stop();
            a = box(20, 30, 2, 0x0080ff);
            b = box(100, 50, 1, 0xff8000);
            var empty:TouchEvent = new TouchEvent(TouchEvent.TOUCH_BEGIN);
            trace("defaults", empty.type, empty.bubbles, empty.cancelable, empty.touchPointID,
                empty.isPrimaryTouchPoint, isNaN(empty.localX), isNaN(empty.localY),
                isNaN(empty.sizeX), isNaN(empty.sizeY), isNaN(empty.pressure), empty.relatedObject === null);
            trace("class", getQualifiedClassName(empty), getQualifiedSuperclassName(empty),
                getDefinitionByName("flash.events::TouchEvent") === TouchEvent);
            trace("constants", TouchEvent.TOUCH_BEGIN, TouchEvent.TOUCH_END, TouchEvent.TOUCH_MOVE,
                TouchEvent.TOUCH_TAP, TouchEvent.TOUCH_OVER, TouchEvent.TOUCH_OUT,
                TouchEvent.TOUCH_ROLL_OVER, TouchEvent.TOUCH_ROLL_OUT);

            // EN: The original and copy keep independent scalar fields and the same related object.
            // RU: Оригинал и клон имеют независимые скаляры и один связанный объект.
            var custom:TouchEvent = new TouchEvent("customTouch", true, true, -7, true,
                3.5, 4.25, 4, 5, 0.5, b, true, false, true);
            custom.isRelatedObjectInaccessible = true;
            var copy:TouchEvent = custom.clone() as TouchEvent;
            custom.touchPointID = 8;
            custom.pressure = 0.25;
            trace("clone", copy !== custom, copy is Event, copy.touchPointID, copy.pressure,
                copy.relatedObject === b, copy.ctrlKey, copy.altKey, copy.shiftKey,
                copy.isRelatedObjectInaccessible, custom.touchPointID, custom.pressure);
            trace("format", empty.toString().indexOf("[TouchEvent") == 0,
                empty.toString().indexOf("touchPointID=0") >= 0);
            a.addEventListener("customTouch", synthetic);
            a.dispatchEvent(custom);

            // EN: Host delivers two independent points, not two virtual mouse presses.
            // RU: Хост доставляет два независимых контакта, а не два нажатия мыши.
            listen(a);
            listen(b);
            addEventListener(TouchEvent.TOUCH_BEGIN, bubble);
            addEventListener(TouchEvent.TOUCH_END, bubble);
            addEventListener(MouseEvent.MOUSE_DOWN, unexpectedMouse);
        }

        private function box(x:Number, y:Number, scale:Number, color:uint):Sprite
        {
            var sprite:Sprite = new Sprite();
            sprite.x = x;
            sprite.y = y;
            sprite.scaleX = scale;
            sprite.scaleY = scale;
            sprite.graphics.beginFill(color);
            sprite.graphics.drawRect(0, 0, 20, 20);
            sprite.graphics.endFill();
            addChild(sprite);
            return sprite;
        }

        private function listen(sprite:Sprite):void
        {
            sprite.addEventListener(TouchEvent.TOUCH_BEGIN, contact);
            sprite.addEventListener(TouchEvent.TOUCH_MOVE, contact);
            sprite.addEventListener(TouchEvent.TOUCH_END, contact);
            sprite.addEventListener(TouchEvent.TOUCH_TAP, contact);
        }

        private function synthetic(event:TouchEvent):void
        {
            trace("synthetic", event.target === a, event.localX, event.localY, event.stageX, event.stageY);
        }

        private function contact(event:TouchEvent):void
        {
            trace("contact", event.type, event.touchPointID, event.isPrimaryTouchPoint,
                event.target === a ? "a" : "b", event.currentTarget === event.target,
                event.localX, event.localY, event.stageX, event.stageY,
                event.sizeX, event.sizeY, event.pressure);
            event.updateAfterEvent();
        }

        private function bubble(event:TouchEvent):void
        {
            trace("bubble", event.touchPointID, event.target === a ? "a" : "b",
                event.currentTarget === this, event.eventPhase);
        }

        private function unexpectedMouse(event:MouseEvent):void
        {
            trace("unexpected mouse");
        }
    }
}
