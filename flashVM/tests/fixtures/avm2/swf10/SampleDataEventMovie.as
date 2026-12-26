// Copyright (c) 2026 bhgv
// EN: Exercise the SWF 10 audio event's managed ByteArray and typed fields.
// RU: Проверить управляемый ByteArray и типизированные поля аудиособытия SWF 10.
package
{
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.events.EventDispatcher;
    import flash.events.SampleDataEvent;
    import flash.system.ApplicationDomain;
    import flash.utils.ByteArray;
    import flash.utils.getDefinitionByName;
    import flash.utils.getQualifiedClassName;
    import flash.utils.getQualifiedSuperclassName;


    // EN: A document with one independent dispatcher, no audio device.
    // RU: Документ с одним независимым диспетчером, без аудиоустройства.
    public final class SampleDataEventMovie extends MovieClip
    {
        private var dispatcher:EventDispatcher; // EN/RU: Independent recipient / Независимый получатель.


        // EN: Verify construction, reflection, cloning, mutable payload and dispatch.
        // RU: Проверить создание, рефлексию, клонирование, изменение данных и доставку.
        public function SampleDataEventMovie()
        {
            super();
            stop();
            var empty:SampleDataEvent = new SampleDataEvent(SampleDataEvent.SAMPLE_DATA);
            trace("defaults", empty.type, empty.position, empty.data === null, empty.bubbles, empty.cancelable);
            trace("format", empty.toString());
            trace("class", getQualifiedClassName(empty), getQualifiedSuperclassName(empty),
                getDefinitionByName("flash.events::SampleDataEvent") === SampleDataEvent,
                ApplicationDomain.currentDomain.hasDefinition("flash.events.SampleDataEvent"));

            // EN: The original and cloned event retain one ByteArray, not a byte copy.
            // RU: Исходное и клонированное события удерживают один ByteArray, а не копию байтов.
            var bytes:ByteArray = new ByteArray();
            bytes.writeFloat(0.25);
            var original:SampleDataEvent = new SampleDataEvent(SampleDataEvent.SAMPLE_DATA, true, true, 12.5, bytes);
            var base:Event = original.clone();
            var copied:SampleDataEvent = base as SampleDataEvent;
            trace("clone", copied !== original, copied is SampleDataEvent, copied.type,
                copied.position, copied.bubbles, copied.cancelable, copied.data === bytes, copied.target === null);
            copied.data.position = 0;
            trace("shared", copied.data.readFloat(), original.data.position);
            original.position = -2.5;
            original.data = new ByteArray();
            original.data.writeFloat(-0.5);
            trace("mutable", original.position, copied.position, copied.data === bytes, original.data !== copied.data);

            dispatcher = new EventDispatcher();
            dispatcher.addEventListener(SampleDataEvent.SAMPLE_DATA, onSamples);
            trace("delivered", dispatcher.dispatchEvent(original), original.target === dispatcher,
                original.currentTarget === null);
            original.data = null;
            trace("null", original.data === null, copied.data.length);
        }


        // EN: Receive the authored event and check its actual payload and dispatch target.
        // RU: Получить созданное событие и проверить его данные и цель доставки.
        private function onSamples(event:SampleDataEvent):void
        {
            event.data.position = 0;
            trace("listener", event.position, event.data.readFloat(), event.target === dispatcher);
        }
    }
}
