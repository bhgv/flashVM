// Copyright (c) 2026 bhgv
// EN: Exercise native event inheritance, virtual cloning and nested delivery.
// RU: Проверить наследование событий, виртуальное копирование и вложенную доставку.
package demo
{
    import flash.display.Sprite;
    import flash.events.Event;
    import flash.events.EventDispatcher;
    import flash.events.EventPhase;
    import flash.events.IEventDispatcher;
    import flash.events.ProgressEvent;

    public final class EventSubclassMovie extends Sprite
    {
        private var first:EventDispatcher;      // Initial receiver / Первый получатель.
        private var delegate:EventDispatcher;   // Public relay target / Открытая цель ретрансляции.
        private var relay:ProbeDispatcher;      // Authored dispatcher / Авторский диспетчер.
        private var original:RoutedEvent;       // Source of the nested dispatch / Исходное событие.


        // EN: Check both computed calls and native dispatch with rooted authored payloads.
        // RU: Проверить вычисляемые вызовы и нативную доставку с авторскими данными.
        public function EventSubclassMovie()
        {
            first = new EventDispatcher();
            delegate = new EventDispatcher();
            relay = new ProbeDispatcher(delegate);
            first.addEventListener("notice", forward);
            var registered:IEventDispatcher = relay;
            registered.addEventListener("notice", receive);
            original = new RoutedEvent({message: "shared"});
            var name:String = original.cloneMember;
            var copy:Function = original[name];
            var pristine:RoutedEvent = copy() as RoutedEvent;
            trace("direct", pristine !== original, pristine.payload === original.payload,
                pristine.target === null, pristine.currentTarget === null, original.calls);
            trace("format", String(original));
            trace("complete", first.dispatchEvent(original), original.target === first,
                original.currentTarget === null, original.isDefaultPrevented(), original.calls, relay.calls);
            trace("dispatcher", first.toString(), relay.toString(), registered.willTrigger("notice"));
            registered.removeEventListener("notice", receive);
            trace("removed", registered.hasEventListener("notice"));

            var progress:ProgressEvent = new ProbeProgress();
            var loaded:String = "bytesLoaded";
            progress[loaded] = 9;
            trace("progress", progress[loaded], progress.bytesTotal, progress.toString(),
                progress.clone() is ProgressEvent, progress.clone() is ProbeProgress);
            progress[loaded] = -1;
            trace("wrapped", progress[loaded], progress.bytesTotal);
            trace("baseClone", new PlainNotice().clone() is PlainNotice);
            constants();
        }


        // EN: Read Player 9 constants through computed keys to exercise native lookup.
        // RU: Прочитать константы Player 9 по вычисляемым ключам для проверки нативного поиска.
        private function constants():void
        {
            var eventClass:* = Event;
            var keys:Array = ["ACTIVATE", "ADDED", "ADDED_TO_STAGE", "CANCEL", "CHANGE", "CLOSE",
                "COMPLETE", "CONNECT", "DEACTIVATE", "ENTER_FRAME", "FULLSCREEN", "ID3", "INIT",
                "MOUSE_LEAVE", "OPEN", "REMOVED", "REMOVED_FROM_STAGE", "RENDER", "RESIZE", "SCROLL",
                "SELECT", "SOUND_COMPLETE", "TAB_CHILDREN_CHANGE", "TAB_ENABLED_CHANGE", "TAB_INDEX_CHANGE", "UNLOAD"];
            var values:Array = [];
            for each (var key:String in keys)
            {
                values.push(eventClass[key]);
            }
            trace("constants", values.join(","));
            var phase:* = EventPhase;
            trace("phases", phase["CAPTURING_PHASE"], phase["AT_TARGET"], phase["BUBBLING_PHASE"]);
        }


        // EN: Cancel only the original, then redispatch it from inside its handler.
        // RU: Отменить только оригинал и повторно отправить его из обработчика.
        private function forward(value:Event):void
        {
            value.preventDefault();
            var channel:IEventDispatcher = relay;
            var result:Boolean = channel.dispatchEvent(value);
            trace("forward", result, value === original, value.currentTarget === first,
                value.isDefaultPrevented(), relay.hasEventListener(value.type));
        }


        // EN: Check the clone's actual class, independent state and delegate target.
        // RU: Сверить действительный класс копии, её состояние и делегированную цель.
        private function receive(value:Event):void
        {
            var notice:RoutedEvent = value as RoutedEvent;
            trace("relay", notice !== null, notice !== original, notice.payload === original.payload,
                value.target === delegate, value.currentTarget === delegate, value.eventPhase,
                value.isDefaultPrevented());
        }
    }
}

import flash.events.Event;
import flash.events.EventDispatcher;
import flash.events.ProgressEvent;


// EN: Keep an authored payload alongside the native Event fields.
// RU: Хранить авторские данные рядом с нативными полями Event.
class NoticeEvent extends Event
{
    public var calls:int;        // Virtual clone calls / Число виртуальных вызовов clone.
    private var data:Object;     // Payload retained by the object / Удерживаемые данные.


    // EN: Initialize the native flags and retain payload for listeners.
    // RU: Инициализировать нативные флаги и удержать данные для слушателей.
    public function NoticeEvent(payload:Object)
    {
        super("notice", true, true);
        data = payload;
    }


    // EN: Return the authored value to listeners.
    // RU: Вернуть авторское значение слушателям.
    public function get payload():Object
    {
        return data;
    }


    // EN: Use both a native getter and a public authored getter in event formatting.
    // RU: Использовать нативный и авторский getter при форматировании события.
    override public function toString():String
    {
        return formatToString("Notice", "type", "cancelable", "calls");
    }
}


// EN: Override clone on a second authored level above Event.
// RU: Переопределить clone на втором авторском уровне над Event.
class RoutedEvent extends NoticeEvent
{
    // EN: Forward the payload to the immediate script parent.
    // RU: Передать данные ближайшему авторскому предку.
    public function RoutedEvent(payload:Object)
    {
        super(payload);
    }


    // EN: Supply a computed public method key.
    // RU: Предоставить вычисляемое открытое имя метода.
    public function get cloneMember():String
    {
        return "clone";
    }


    // EN: Create an undelivered instance retaining the authored data.
    // RU: Создать экземпляр с авторскими данными до его доставки.
    override public function clone():Event
    {
        calls++;
        return new RoutedEvent(payload);
    }


    // EN: Preserve the authored parent's format through callsuper.
    // RU: Сохранить формат авторского предка через callsuper.
    override public function toString():String
    {
        return super.toString() + " routed";
    }
}


// EN: Exercise an authored dispatcher with a delegated event target.
// RU: Проверить авторский диспетчер с делегированной целью.
class ProbeDispatcher extends EventDispatcher
{
    public var calls:int; /* Dispatches through the override / Вызовы переопределённого dispatchEvent. */


    // EN: Retain the supplied event target through the native constructor.
    // RU: Удержать делегированную цель через нативный конструктор.
    public function ProbeDispatcher(target:EventDispatcher)
    {
        super(target);
    }


    // EN: Count dispatches and use the native lexical implementation.
    // RU: Учесть вызов и обратиться к нативной лексической реализации.
    override public function dispatchEvent(event:Event):Boolean
    {
        calls++;
        return super.dispatchEvent(event);
    }
}


// EN: Read and write a typed native payload through authored accessors.
// RU: Читать и менять типизированные нативные данные через авторские аксессоры.
class ProbeProgress extends ProgressEvent
{
    // EN: Initialize both native counters.
    // RU: Инициализировать оба нативных счётчика.
    public function ProbeProgress()
    {
        super(ProgressEvent.PROGRESS, false, false, 4, 20);
    }


    // EN: Derive the visible count from the native base value.
    // RU: Вычислить видимый счётчик из значения нативной базы.
    override public function get bytesLoaded():uint
    {
        return super.bytesLoaded + 1;
    }


    // EN: Store the new count through the lexical setter.
    // RU: Сохранить новый счётчик через лексический setter.
    override public function set bytesLoaded(value:uint):void
    {
        super.bytesLoaded = value;
    }


    // EN: Call the native formatter through super with the derived getter.
    // RU: Вызвать через super нативное форматирование с производным getter.
    override public function toString():String
    {
        return super.toString();
    }
}


// EN: Inherit the base clone without adding one to the authored class.
// RU: Унаследовать базовый clone без авторского переопределения.
class PlainNotice extends Event
{
    // EN: Supply a custom type with the Event flag defaults.
    // RU: Передать имя события с флагами Event по умолчанию.
    public function PlainNotice()
    {
        super("plain");
    }
}
