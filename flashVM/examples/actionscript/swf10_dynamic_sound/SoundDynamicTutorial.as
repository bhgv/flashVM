// Copyright (c) 2026 bhgv
// EN: Generate a short, low-amplitude calibration signal in two blocks.
// RU: Сгенерировать короткий калибровочный сигнал низкого уровня двумя блоками.
package
{
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.events.SampleDataEvent;
    import flash.media.Sound;
    import flash.media.SoundChannel;


    public final class SoundDynamicTutorial extends MovieClip
    {
        private var sound:Sound; // EN/RU: Event source / Источник событий.
        private var channel:SoundChannel; // EN/RU: Playback control / Управление голосом.


        // EN: Register the producer before requesting a channel.
        // RU: Зарегистрировать производителя до запроса канала.
        public function SoundDynamicTutorial()
        {
            super();
            sound = new Sound();
            sound.addEventListener(SampleDataEvent.SAMPLE_DATA, provide);
            channel = sound.play();
            if (channel == null)
            {
                trace("no streaming host");
                return;
            }
            channel.addEventListener(Event.SOUND_COMPLETE, finished);
            trace("queued");
        }


        // EN: Provide 4096 frames then a short 32-frame tail; position counts frames.
        // RU: Выдать 4096 кадров, затем короткий хвост 32 кадра; position считает кадры.
        private function provide(event:SampleDataEvent):void
        {
            var count:int = event.position == 0 ? 4096 : 32;
            for (var i:int = 0; i < count; i++)
            {
                // EN: 64-frame period, low gain, two identical channels.
                // RU: Период 64 кадра, малый уровень, два одинаковых канала.
                var value:Number = (i % 64 < 32 ? 0.125 : -0.125);
                event.data.writeFloat(value);
                event.data.writeFloat(value);
            }
            trace("block", event.position, count);
        }


        // EN: Release subscriptions after the native voice drains.
        // RU: Снять подписки после доигрывания нативного голоса.
        private function finished(event:Event):void
        {
            sound.removeEventListener(SampleDataEvent.SAMPLE_DATA, provide);
            channel.removeEventListener(Event.SOUND_COMPLETE, finished);
            trace("complete", event.target === channel);
        }
    }
}
