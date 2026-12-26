// Copyright (c) 2026 bhgv
// EN: Verify deferred dynamic requests, final payload and cancellation.
// RU: Проверить отложенные запросы генерации, последний блок и отмену.
package
{
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.events.SampleDataEvent;
    import flash.media.Sound;
    import flash.media.SoundChannel;
    import flash.media.SoundMixer;
    import flash.utils.ByteArray;
    import flash.utils.Endian;


    public final class SoundDynamicMovie extends MovieClip
    {
        private var source:Sound; // EN/RU: Current source / Текущий источник.
        private var channel:SoundChannel; // EN/RU: Current voice / Текущий голос.


        // EN: Queue a cancelled voice and the real stream before the first poll.
        // RU: Поставить отменённый и рабочий голос в очередь до первого опроса.
        public function SoundDynamicMovie()
        {
            super();
            var cancelled:Sound = new Sound();
            cancelled.addEventListener(SampleDataEvent.SAMPLE_DATA, unexpected);
            var unused:SoundChannel = cancelled.play();
            unused.addEventListener(Event.SOUND_COMPLETE, unexpected);
            unused.stop();

            var allCancelled:Sound = new Sound();
            allCancelled.addEventListener(SampleDataEvent.SAMPLE_DATA, unexpected);
            var allChannel:SoundChannel = allCancelled.play();
            allChannel.addEventListener(Event.SOUND_COMPLETE, unexpected);
            SoundMixer.stopAll();

            source = new Sound();
            source.addEventListener(SampleDataEvent.SAMPLE_DATA, sample);
            channel = source.play();
            channel.addEventListener(Event.SOUND_COMPLETE, completed);
            trace("queued", channel != null);
        }


        // EN: Detect a callback to the already stopped channel.
        // RU: Обнаружить вызов для уже остановленного канала.
        private function unexpected(event:Event):void
        {
            trace("unexpected", event.type);
        }


        // EN: Supply a full block then replace the last buffer in little-endian.
        // RU: Предоставить полный блок и заменить последний буфер на little-endian.
        private function sample(event:SampleDataEvent):void
        {
            trace("sample", event.position, event.target === source, event.data.length);
            var i:int;
            if (event.position == 0)
            {
                for (i = 0; i < 4096; i++)
                {
                    event.data.writeFloat(0.25);
                    event.data.writeFloat(-0.5);
                }
            }
            else
            {
                var finalBlock:ByteArray = new ByteArray();
                finalBlock.endian = Endian.LITTLE_ENDIAN;
                for (i = 0; i < 32; i++)
                {
                    finalBlock.writeFloat(-0.25);
                    finalBlock.writeFloat(0.5);
                }
                finalBlock.position = 0;
                event.data = finalBlock;
            }
        }


        // EN: Natural completion starts a zero-length producer.
        // RU: Естественное завершение запускает пустой источник.
        private function completed(event:Event):void
        {
            trace("complete", event.target === channel);
            source = new Sound();
            source.addEventListener(SampleDataEvent.SAMPLE_DATA, empty);
            channel = source.play();
            channel.addEventListener(Event.SOUND_COMPLETE, emptyComplete);
        }


        // EN: Leave an empty block, which must complete with no native samples.
        // RU: Оставить пустой блок, который должен завершиться без нативных данных.
        private function empty(event:SampleDataEvent):void
        {
            trace("empty", event.position);
        }


        // EN: Start a stream which stops inside its own second data handler.
        // RU: Запустить поток, останавливающийся внутри второго обработчика.
        private function emptyComplete(event:Event):void
        {
            trace("empty complete", event.target === channel);
            source = new Sound();
            source.addEventListener(SampleDataEvent.SAMPLE_DATA, stopDuring);
            channel = source.play();
            channel.addEventListener(Event.SOUND_COMPLETE, unexpected);
        }


        // EN: Supply a full initial block, then cancel while processing refill.
        // RU: Выдать полный первый блок, затем отменить во время пополнения.
        private function stopDuring(event:SampleDataEvent):void
        {
            trace("stop sample", event.position);
            if (event.position != 0)
            {
                channel.stop();
                trace("stopped");
                return;
            }
            for (var i:int = 0; i < 4096; i++)
            {
                event.data.writeFloat(0);
                event.data.writeFloat(0);
            }
        }
    }
}
