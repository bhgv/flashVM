// Copyright (c) 2026 bhgv
// [GC:] EN: Retain only the cloned event across a host-driven collection.
// RU: Удержать только клон события через сборку мусора, вызванную хостом.
package
{
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.events.SampleDataEvent;
    import flash.utils.ByteArray;


    // EN: The second exit-frame reads the buffer through the managed event slot.
    // RU: Второй exit-frame читает буфер через управляемое поле события.
    public final class SampleDataEventGCMovie extends MovieClip
    {
        private var retained:SampleDataEvent; // [GC:] EN/RU: Sole surviving payload root / Единственный корень данных.
        private var frames:int = 0;           // EN/RU: Exit-frame count / Число exit-frame.


        // EN: Construct a buffer and event whose only surviving owner is a clone.
        // RU: Создать буфер и событие, единственный оставшийся владелец — клон.
        public function SampleDataEventGCMovie()
        {
            super();
            var bytes:ByteArray = new ByteArray();
            bytes.writeFloat(0.75);
            bytes.position = 0;
            var event:SampleDataEvent = new SampleDataEvent(SampleDataEvent.SAMPLE_DATA, false, false, 32, bytes);
            retained = event.clone() as SampleDataEvent;
            addEventListener(Event.EXIT_FRAME, verifyAfterGC);
            trace("created", retained.position, retained.data.length);
        }


        // [GC:] EN: The timeline runner explicitly collects between the first and second ticks.
        // RU: Тестовый runner явно запускает GC между первым и вторым тактами.
        private function verifyAfterGC(event:Event):void
        {
            frames++;
            if (frames != 2)
            {
                return;
            }
            trace("retained", retained.position, retained.data.readFloat(), retained.data.position);
            removeEventListener(Event.EXIT_FRAME, verifyAfterGC);
            retained = null;
        }
    }
}
