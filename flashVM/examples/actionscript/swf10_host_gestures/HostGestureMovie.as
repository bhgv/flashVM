// Copyright (c) 2026 bhgv
// EN: Host-declared gestures and actual native delivery to a transformed target.
// RU: Жесты от хоста и нативная доставка в трансформированную цель.
package
{
    import flash.display.MovieClip;
    import flash.display.Sprite;
    import flash.events.GestureEvent;
    import flash.events.GesturePhase;
    import flash.events.TransformGestureEvent;
    import flash.events.PressAndTapGestureEvent;
    import flash.events.MouseEvent;
    import flash.ui.Multitouch;
    import flash.ui.MultitouchInputMode;
    import flash.utils.getDefinitionByName;


    public final class HostGestureMovie extends MovieClip
    {
        private var box:Sprite;


        // EN: Install listeners and read an independent capability snapshot.
        // RU: Установить слушателей и прочитать независимый снимок возможностей.
        public function HostGestureMovie()
        {
            super();
            stop();
            var api:Object = getDefinitionByName("flash.ui::Multitouch");
            var list:Vector.<String> = api.supportedGestures as Vector.<String>;
            trace("capabilities", api.supportsGestureEvents, list.length, list.fixed, list.join(","));
            list[0] = "changed";
            var another:Vector.<String> = api.supportedGestures as Vector.<String>;
            trace("snapshot", list !== another, another[0], list[0]);
            Multitouch.inputMode = MultitouchInputMode.NONE;

            box = new Sprite();
            box.x = 20;
            box.y = 30;
            box.scaleX = box.scaleY = 2;
            box.graphics.beginFill(0x2070a0);
            box.graphics.drawRect(0, 0, 30, 30);
            box.graphics.endFill();
            addChild(box);
            box.addEventListener(TransformGestureEvent.GESTURE_PAN, transformEvent);
            box.addEventListener(TransformGestureEvent.GESTURE_ROTATE, transformEvent);
            box.addEventListener(TransformGestureEvent.GESTURE_ZOOM, transformEvent);
            box.addEventListener(TransformGestureEvent.GESTURE_SWIPE, transformEvent);
            box.addEventListener(GestureEvent.GESTURE_TWO_FINGER_TAP, twoFingerTap);
            box.addEventListener(PressAndTapGestureEvent.GESTURE_PRESS_AND_TAP, pressAndTap);
            addEventListener(TransformGestureEvent.GESTURE_PAN, bubble);
            addEventListener(MouseEvent.MOUSE_DOWN, unexpectedMouse);
        }


        // EN: Verify exact event fields and neutral defaults.
        // RU: Проверить точные поля и нейтральные значения по умолчанию.
        private function transformEvent(event:TransformGestureEvent):void
        {
            trace("transform", event.type, event.phase, event.target === box,
                event.currentTarget === box, event.localX, event.localY, event.stageX, event.stageY,
                event.scaleX, event.scaleY, event.rotation, event.offsetX, event.offsetY,
                event.ctrlKey, event.cancelable);
            event.updateAfterEvent();
        }


        // EN: The original target and stage snapshot survive bubbling.
        // RU: Исходная цель и снимок сцены сохраняются при всплытии.
        private function bubble(event:TransformGestureEvent):void
        {
            trace("bubble", event.target === box, event.currentTarget === this,
                event.localX, event.stageX, event.eventPhase);
        }


        // EN: Simple taps use the base gesture event, not a transform event.
        // RU: Простые касания используют базовый жест, не TransformGestureEvent.
        private function twoFingerTap(event:GestureEvent):void
        {
            trace("two", event.phase, event.target === box, event.localX,
                event.stageX, event is TransformGestureEvent);
        }


        // EN: The second point is snapshotted independently of the first.
        // RU: Снимок второй точки независим от первой.
        private function pressAndTap(event:PressAndTapGestureEvent):void
        {
            trace("press", event.phase, event.localX, event.localY, event.stageX, event.stageY,
                event.tapLocalX, event.tapLocalY, event.tapStageX, event.tapStageY);
            box.x = 24;
            trace("stable", event.stageX, event.tapStageX);
            event.tapLocalX = 9;
            trace("modified", event.tapStageX, event.tapStageY);
            box.x = 20;
        }


        private function unexpectedMouse(event:MouseEvent):void
        {
            trace("unexpected mouse");
        }
    }
}
