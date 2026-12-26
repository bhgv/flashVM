// Copyright (c) 2026 bhgv
// EN: A malformed refill must stop the current native voice without completion.
// RU: Некорректный блок должен остановить текущий голос без завершения.
package
{
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.events.SampleDataEvent;
    import flash.media.Sound;
    import flash.media.SoundChannel;


    public final class SoundDynamicBadBlockMovie extends MovieClip
    {
        private var sound:Sound; // EN/RU: Retained producer / Производитель.


        // EN: Start a valid dynamic source. / RU: Запустить корректный источник.
        public function SoundDynamicBadBlockMovie()
        {
            super();
            sound = new Sound();
            sound.addEventListener(SampleDataEvent.SAMPLE_DATA, provide);
            var channel:SoundChannel = sound.play();
            channel.addEventListener(Event.SOUND_COMPLETE, unexpected);
        }


        // EN: Return one full block, then an invalid incomplete stereo frame.
        // RU: Вернуть полный блок, затем неверный неполный стереокадр.
        private function provide(event:SampleDataEvent):void
        {
            trace("block", event.position);
            if (event.position != 0)
            {
                event.data.writeByte(1);
                return;
            }
            for (var i:int = 0; i < 4096; i++)
            {
                event.data.writeFloat(0.25);
                event.data.writeFloat(-0.5);
            }
        }


        // EN: Detect a false natural completion. / RU: Обнаружить ложное завершение.
        private function unexpected(event:Event):void
        {
            trace("unexpected", event.type);
        }
    }
}
