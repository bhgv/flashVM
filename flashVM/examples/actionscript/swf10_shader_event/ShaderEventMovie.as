// Copyright (c) 2026 bhgv
// [GC:] EN: Exercise authored completion payloads through two owner ticks.
// RU: Проверить созданные данные завершения через два такта владельца.
package
{
    import flash.display.BitmapData;
    import flash.display.MovieClip;
    import flash.display.ShaderJob;
    import flash.events.Event;
    import flash.events.EventDispatcher;
    import flash.events.IEventDispatcher;
    import flash.events.ShaderEvent;
    import flash.system.ApplicationDomain;
    import flash.utils.ByteArray;
    import flash.utils.getDefinitionByName;
    import flash.utils.getQualifiedClassName;
    import flash.utils.getQualifiedSuperclassName;


    // EN: Independent document, no GPU or asynchronous computation.
    // RU: Независимый документ, без GPU и асинхронного вычисления.
    public final class ShaderEventMovie extends MovieClip
    {
        private var retained:ShaderEvent; // [GC:] EN/RU: Sole surviving payload root / Единственный корень данных.
        private var job:ShaderJob;        // EN/RU: Event recipient / Получатель события.
        private var ticks:int = 0;       // EN/RU: Number of owner frame callbacks / Число кадровых вызовов.


        // EN: Check defaults, typed properties, reflection and shared clone payload.
        // RU: Проверить значения по умолчанию, типы, рефлексию и общие данные клона.
        public function ShaderEventMovie()
        {
            super();
            var empty:ShaderEvent = new ShaderEvent(ShaderEvent.COMPLETE);
            trace("default", empty.type, empty.bubbles, empty.cancelable,
                empty.bitmapData === null, empty.byteArray === null, empty.vector === null);
            trace("format", empty.toString());
            trace("class", getQualifiedClassName(empty), getQualifiedSuperclassName(empty),
                getDefinitionByName("flash.events::ShaderEvent") === ShaderEvent,
                ApplicationDomain.currentDomain.hasDefinition("flash.events.ShaderEvent"));
            var bitmap:BitmapData = new BitmapData(1, 1, false, 0x123456);
            var bytes:ByteArray = new ByteArray();
            bytes.writeFloat(0.75);
            bytes.position = 0;
            var numbers:Vector.<Number> = new Vector.<Number>(2);
            numbers[0] = 2.5;
            numbers[1] = -3.25;
            var event:ShaderEvent = new ShaderEvent("complete", true, true, bitmap, bytes, numbers);
            retained = event.clone() as ShaderEvent;
            trace("clone", retained !== event, retained is Event, retained.bubbles, retained.cancelable,
                retained.bitmapData === bitmap, retained.byteArray === bytes, retained.vector === numbers,
                retained.target === null);
            // EN: Dynamic AS3 assignment must still enforce the declared Vector type.
            // RU: Динамическое присваивание AS3 обязано проверять объявленный тип Vector.
            var dynamicEvent:Object = event;
            try
            {
                dynamicEvent.vector = new Vector.<int>();
            }
            catch (error:TypeError)
            {
                trace("coercion", error.errorID, event.vector === numbers);
            }
            // EN: Replacing the source's slots does not change the clone's references.
            // RU: Замена полей источника не меняет ссылки клона.
            event.bitmapData = null;
            event.byteArray = null;
            event.vector = null;
            trace("mutable", event.bitmapData === null, event.byteArray === null, event.vector === null,
                retained.vector.length, retained.vector[1]);
            job = new ShaderJob();
            trace("dispatcher", job is EventDispatcher, job is IEventDispatcher);
            job.addEventListener(ShaderEvent.COMPLETE, onComplete);
            addEventListener(Event.EXIT_FRAME, onFrame);
        }


        // [GC:] EN: Second callback follows a host GC; dispatch the surviving clone.
        // RU: Второй вызов следует после GC хоста; доставить сохранившийся клон.
        private function onFrame(event:Event):void
        {
            ticks++;
            if (ticks != 2)
            {
                return;
            }
            trace("retained", retained.bitmapData.getPixel32(0, 0).toString(16),
                retained.byteArray.readFloat(), retained.vector[0]);
            trace("delivery", job.dispatchEvent(retained), retained.target === job,
                retained.currentTarget === null, retained.isDefaultPrevented());
            job.removeEventListener("complete", onComplete);
            trace("removed", job.hasEventListener("complete"));
            removeEventListener(Event.EXIT_FRAME, onFrame);
            retained = null;
            job = null;
        }


        // EN: Observe a typed non-display dispatch; prevent the default action.
        // RU: Проверить типизированную доставку вне сцены; отменить действие по умолчанию.
        private function onComplete(event:ShaderEvent):void
        {
            trace("listener", event.target === job, event.currentTarget === job,
                event.vector[1], event.byteArray.position);
            event.preventDefault();
        }
    }
}
