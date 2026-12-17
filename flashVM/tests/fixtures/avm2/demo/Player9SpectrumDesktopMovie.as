/* Copyright (c) 2026 bhgv
 * EN: Read a known stereo timeline tone from the desktop output.
 * RU: Прочитать заданный стереосигнал таймлайна из настольного вывода.
 */
package demo
{
    import flash.display.Sprite;
    import flash.events.Event;
    import flash.media.SoundMixer;
    import flash.utils.ByteArray;

    public final class Player9SpectrumDesktopMovie extends Sprite
    {
        private var elapsed:int; /* Owner frames elapsed since audio startup. */
        private var data:ByteArray = new ByteArray(); /* Reused probe buffer. */


        /* EN: Poll after the audio worker has had a chance to submit samples.
         * RU: Проверить отсчёты после запуска потока звукового вывода. */
        public function Player9SpectrumDesktopMovie()
        {
            addEventListener(Event.ENTER_FRAME, readTone);
        }


        /* EN: Match the generated positive left and negative right values.
         * RU: Сверить положительный левый и отрицательный правый отсчёты генератора. */
        private function readTone(event:Event):void
        {
            if (SoundMixer.areSoundsInaccessible())
            {
                throw new Error("Main timeline audio should be accessible");
            }
            SoundMixer.computeSpectrum(data);
            var left:Number = data.readFloat();
            data.position = 1024;
            if (left == 0.25 && data.readFloat() == -0.125)
            {
                removeEventListener(Event.ENTER_FRAME, readTone);
            }
            else if (++elapsed == 24)
            {
                throw new Error("The audio worker did not expose the expected stereo window");
            }
        }
    }
}
