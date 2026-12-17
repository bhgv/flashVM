/* Copyright (c) 2026 bhgv
 * EN: Drive typed Sound downloads and independent SoundChannel voices.
 * RU: Проверить загрузку Sound и независимые голоса SoundChannel.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.errors.IOError;
    import flash.events.Event;
    import flash.media.Camera;
    import flash.media.Microphone;
    import flash.media.Sound;
    import flash.media.SoundChannel;
    import flash.media.SoundMixer;
    import flash.media.SoundTransform;
    import flash.net.URLRequest;

    public final class Player9AudioMovie extends MovieClip
    {
        private var sound:Sound;
        private var cancelled:Sound;
        private var first:SoundChannel;
        private var second:SoundChannel;
        private var stopped:Boolean;


        /* EN: Check both the accepted load and the cancellation of a separate load.
         * RU: Сверить принятый запрос загрузки и отмену отдельного запроса. */
        public function Player9AudioMovie()
        {
            for each (var kind:Class in [Camera, Microphone, SoundMixer, SoundChannel])
            {
                var code:int = 0;
                try
                {
                    new kind();
                }
                catch (error:ArgumentError)
                {
                    code = error.errorID;
                }
                if (code != 2012)
                {
                    throw new Error("Expected a factory-only media class");
                }
            }
            var master:SoundTransform = SoundMixer.soundTransform;
            trace("master default", master.volume, master.leftToLeft, master.rightToRight);
            SoundMixer.soundTransform = new SoundTransform(0.5);
            master.volume = 0;
            trace("master initial", SoundMixer.soundTransform.volume);
            sound = new Sound();
            cancelled = new Sound();
            sound.addEventListener(Event.COMPLETE, loaded);
            cancelled.addEventListener(Event.COMPLETE, unexpected);
            sound.load(new URLRequest("tone.mp3"));
            cancelled.load(new URLRequest("cancel.mp3"));
            trace("audio pending", sound.isBuffering, sound.url, sound.bytesTotal, cancelled.isBuffering);
            cancelled.close();
            var errorID:int;
            try
            {
                cancelled.close();
            }
            catch (error:IOError)
            {
                errorID = error.errorID;
            }
            trace("audio cancelled", cancelled.isBuffering, errorID);
        }


        /* EN: Reject any completion for the withdrawn request.
         * RU: Отклонить завершение отозванного запроса. */
        private function unexpected(event:Event):void
        {
            throw new Error("Cancelled Sound completed");
        }


        /* EN: Play two voices and verify that the returned transform is a snapshot.
         * RU: Запустить два голоса и сверить независимость снимка преобразования. */
        private function loaded(event:Event):void
        {
            trace("audio loaded", event.target === sound, sound.bytesLoaded === sound.bytesTotal,
                sound.bytesTotal > 0, sound.isBuffering, sound.url);
            first = sound.play(0, 0, new SoundTransform(0.5, 0));
            second = sound.play();
            var snapshot:SoundTransform = first.soundTransform;
            snapshot.volume = 0;
            trace("voices", first !== second, first.soundTransform.volume, second.soundTransform.volume);
            first.soundTransform = new SoundTransform(0.75, 0.25);
            trace("voice transform", first.soundTransform.volume, first.soundTransform.pan, second.soundTransform.pan);
            addEventListener(Event.ENTER_FRAME, tick);
        }


        /* EN: Stop one voice and confirm the second advances before stopping the mixer.
         * RU: Остановить один голос и проверить продвижение второго до остановки микшера. */
        private function tick(event:Event):void
        {
            if (!stopped)
            {
                trace("voice position", first.position > 0, second.position > 0);
                trace("voice peaks", first.leftPeak > 0, first.rightPeak > first.leftPeak,
                    second.leftPeak > 0, second.leftPeak == second.rightPeak);
                first.stop();
                var silence:SoundTransform = new SoundTransform(1);
                silence.leftToLeft = silence.rightToRight = 0;
                SoundMixer.soundTransform = silence;
                silence.leftToLeft = 1;
                trace("master mute", SoundMixer.soundTransform.leftToLeft, SoundMixer.soundTransform.rightToRight);
                stopped = true;
            }
            else
            {
                trace("voice stopped", first.position === 0, second.position > 0);
                trace("voice silent", first.leftPeak === 0, first.rightPeak === 0, second.rightPeak > 0);
                SoundMixer.soundTransform = new SoundTransform(1);
                SoundMixer.stopAll();
                removeEventListener(Event.ENTER_FRAME, tick);
            }
        }
    }
}
