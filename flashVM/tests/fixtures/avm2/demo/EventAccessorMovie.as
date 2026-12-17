// Copyright (c) 2026 bhgv
// EN: Check both sides of native event properties in Flex-built ABC.
// RU: Проверить обе стороны нативных свойств событий в ABC из Flex.
package demo
{
    import flash.display.Sprite;
    import flash.events.ActivityEvent;
    import flash.events.DataEvent;
    import flash.events.FullScreenEvent;
    import flash.events.HTTPStatusEvent;
    import flash.events.IOErrorEvent;
    import flash.events.KeyboardEvent;
    import flash.events.MouseEvent;
    import flash.events.StatusEvent;


    public final class EventAccessorMovie extends Sprite
    {
        // EN: Exercise bare events and authored overrides with literal and computed names.
        // RU: Проверить нативные события и авторские переопределения с явными и вычисляемыми именами.
        public function EventAccessorMovie()
        {
            var key:String = "delta";
            var bare:MouseEvent = new MouseEvent("mouseWheel");
            bare[key] = 3;
            trace("bare", bare.delta);
            var wheel:MouseEvent = new WheelGetter();
            wheel[key] = 4;
            trace("getter", wheel.delta, wheel[key]);
            wheel = new WheelSetter();
            wheel[key] = 9;
            trace("pair", wheel.delta, WheelSetter(wheel).baseDelta());
            var keyboard:KeyboardEvent = new ShiftSetter();
            trace("initial", keyboard.shiftKey);
            keyboard.shiftKey = true;
            key = "shiftKey";
            trace("setter", keyboard.shiftKey, keyboard[key]);
            payload();
            statusEvents();
        }


        // EN: Check typed text and data access after writes and native cloning.
        // RU: Проверить типизированные text и data после записи и нативного копирования.
        private function payload():void
        {
            var failure:IOErrorEvent = new LabelError();
            failure.text = "after";
            trace("inherited", failure.text);
            var data:DataEvent = new DataEvent("data", false, false, "original");
            trace("text", data.text, data.data);
            data.data = "replacement";
            var copy:DataEvent = data.clone() as DataEvent;
            trace("data", copy.data, data.text);
        }


        // EN: Check payload preservation when cloning activity, fullscreen and status events.
        // RU: Проверить сохранение полей при копировании событий активности, полного экрана и статуса.
        private function statusEvents():void
        {
            var activity:ActivityEvent = new ActivityEvent("activity", true, true, true);
            trace("activity", activity.activating);
            activity.activating = false;
            var activityCopy:ActivityEvent = activity.clone() as ActivityEvent;
            trace("activityCopy", activityCopy.activating, activityCopy.bubbles, activityCopy.cancelable,
                activity.toString().indexOf("ActivityEvent") >= 0);
            var fullscreen:FullScreenEvent = new FullScreenEvent("fullScreen", true, false, true);
            fullscreen.activating = false;
            var fullCopy:FullScreenEvent = fullscreen.clone() as FullScreenEvent;
            trace("fullscreen", fullscreen.fullScreen, fullCopy.fullScreen, fullCopy.activating,
                fullscreen.toString().indexOf("FullScreenEvent") >= 0);
            var http:HTTPStatusEvent = new HTTPStatusEvent("httpStatus", false, false, 206);
            var httpCopy:HTTPStatusEvent = http.clone() as HTTPStatusEvent;
            trace("http", http.status, httpCopy.status, http.toString().indexOf("HTTPStatusEvent") >= 0);
            var status:StatusEvent = new StatusEvent("status", false, false, "start", "status");
            trace("status", status.code, status.level);
            status.code = "done";
            status.level = "warning";
            var statusCopy:StatusEvent = status.clone() as StatusEvent;
            trace("statusCopy", statusCopy.code, statusCopy.level, status.toString().indexOf("StatusEvent") >= 0);
        }
    }
}

import flash.events.IOErrorEvent;
import flash.events.KeyboardEvent;
import flash.events.MouseEvent;


// EN: Provide a read override while inheriting the write side from MouseEvent.
// RU: Переопределить чтение и унаследовать запись от MouseEvent.
class WheelGetter extends MouseEvent
{
    // EN: Start with a native wheel delta of zero.
    // RU: Создать нативное событие с нулевым смещением колеса.
    public function WheelGetter()
    {
        super("mouseWheel");
    }


    // EN: Add ten to the stored delta.
    // RU: Прибавить десять к сохранённому смещению.
    override public function get delta():int
    {
        return super.delta + 10;
    }
}


// EN: Override the inherited setter independently of the authored getter.
// RU: Переопределить унаследованный сеттер независимо от авторского геттера.
final class WheelSetter extends WheelGetter
{
    // EN: Double value by invoking the native setter.
    // RU: Удвоить value вызовом нативного сеттера.
    override public function set delta(value:int):void
    {
        super.delta = value * 2;
    }


    // EN: Read through the authored getter on the lexical base.
    // RU: Прочитать значение авторским геттером лексической базы.
    public function baseDelta():int
    {
        return super.delta;
    }
}


// EN: Keep the native shiftKey getter beside an authored setter.
// RU: Сохранить нативный геттер shiftKey рядом с авторским сеттером.
final class ShiftSetter extends KeyboardEvent
{
    // EN: Create an event whose initial Shift state is true.
    // RU: Создать событие с начальным состоянием Shift true.
    public function ShiftSetter()
    {
        super("keyDown", true, false, 0, 0, 0, false, false, true);
    }


    // EN: Delegate the inverse of value to the native setter.
    // RU: Передать нативному сеттеру значение, обратное value.
    override public function set shiftKey(value:Boolean):void
    {
        super.shiftKey = !value;
    }
}

// EN: Inherit the text setter through ErrorEvent and override only its getter.
// RU: Унаследовать сеттер text через ErrorEvent и переопределить только геттер.
final class LabelError extends IOErrorEvent
{
    // EN: Initialize the original message in the native object.
    // RU: Инициализировать исходное сообщение нативного объекта.
    public function LabelError()
    {
        super("ioError", false, false, "before");
    }


    // EN: Return the current native message with a trailing marker.
    // RU: Вернуть текущее нативное сообщение с маркером на конце.
    override public function get text():String
    {
        return super.text + "!";
    }
}
