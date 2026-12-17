/* Copyright (c) 2026 bhgv
 * EN: Drive typed Sound downloads and independent SoundChannel voices.
 * RU: Проверить загрузку Sound и независимые голоса SoundChannel.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.display.SimpleButton;
    import flash.display.Sprite;
    import flash.errors.IOError;
    import flash.events.Event;
    import flash.media.Camera;
    import flash.media.Microphone;
    import flash.media.ID3Info;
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
            localSound();
            var master:SoundTransform = SoundMixer.soundTransform;
            trace("master default", master.volume, master.leftToLeft, master.rightToRight);
            SoundMixer.soundTransform = new SoundTransform(0.5);
            master.volume = 0;
            trace("master initial", SoundMixer.soundTransform.volume);
            sound = new Sound();
            cancelled = new Sound();
            sound.addEventListener(Event.COMPLETE, loaded);
            sound.addEventListener(Event.ID3, id3Available);
            trace("id3 pending", sound.id3 === null);
            cancelled.addEventListener(Event.COMPLETE, unexpected);
            cancelled.addEventListener(Event.ID3, unexpected);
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


        /* EN: Change a playing child's routing through its parent and check value copies.
         * RU: Изменить маршрутизацию звучащего потомка через предка и проверить копии. */
        private function localSound():void
        {
            var group:Sprite = new Sprite();
            var button:SimpleButton = new SimpleButton();
            addChild(group);
            group.addChild(button);
            trace("local defaults", group.soundTransform.volume, button.soundTransform.rightToRight);
            var route:SoundTransform = new SoundTransform(0.5);
            route.rightToLeft = 0.25;
            route.leftToRight = -0.125;
            button.soundTransform = route;
            route.volume = 0;
            var copy:SoundTransform = button.soundTransform;
            copy.rightToLeft = 0;
            group.soundTransform = new SoundTransform(0.375);
            trace("local routing", group.soundTransform.volume, button.soundTransform.volume,
                  button.soundTransform.rightToLeft, button.soundTransform.leftToRight);
            try
            {
                group.soundTransform = null;
            }
            catch (error:TypeError)
            {
                trace("local rejected", error.errorID, group.soundTransform.volume);
            }
            removeChild(group);
        }


        /* EN: Reject any completion for the withdrawn request.
         * RU: Отклонить завершение отозванного запроса. */
        private function unexpected(event:Event):void
        {
            throw new Error("Cancelled Sound completed");
        }


        /* EN: Test typed ID3 fields during the availability event, before completion.
         * RU: Проверить поля ID3 во время события доступности до завершения загрузки. */
        private function id3Available(event:Event):void
        {
            var info:ID3Info = sound.id3;
            trace("id3", event.target === sound, info.songName, info.artist, info.album,
                info.year, info.track, info.comment, cancelled.id3 === null);
            var frames:Object = info;
            trace("id3 aliases", frames["TIT2"] === info.songName, frames["TDRC"] === info.year,
                frames["COMM"] === info.comment);
        }


        /* EN: Play two voices and verify that the returned transform is a snapshot.
         * RU: Запустить два голоса и сверить независимость снимка преобразования. */
        private function loaded(event:Event):void
        {
            try
            {
                trace("audio metadata", sound.id3 !== null);
            }
            catch (error:SecurityError)
            {
                trace("audio metadata denied", error.errorID);
            }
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
