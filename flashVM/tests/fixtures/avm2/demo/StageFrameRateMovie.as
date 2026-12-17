/* Copyright (c) 2026 bhgv
 * EN: Exercise the mutable Stage clock without modifying the authored SWF metadata.
 * RU: Проверить изменяемые часы Stage при сохранении метаданных исходного SWF.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.events.Event;

    public class StageFrameRateMovie extends MovieClip
    {
        private var tick:int; /* Count real owner ticks after the constructor. */

        /* EN: Exercise the accepted clock range and set a known rate for timed advancement.
         * RU: Проверить допустимый диапазон и задать известную частоту для тиков по времени. */
        public function StageFrameRateMovie()
        {
            trace("authored|" + stage.frameRate);
            stage.frameRate = 0;
            trace("minimum|" + stage.frameRate);
            stage.frameRate = 1001;
            trace("maximum|" + stage.frameRate);
            stage.frameRate = Number.NaN;
            trace("finite|" + stage.frameRate);
            stage.frameRate = 25;
            addEventListener(Event.ENTER_FRAME, entered);
        }

        /* EN: Change the period in a frame callback, then report later ticks at the new rate.
         * RU: Изменить период в обработчике кадра и показать следующие тики с новой частотой. */
        private function entered(event:Event):void
        {
            ++tick;
            trace("tick|" + tick + "|" + stage.frameRate);
            if (tick === 1)
            {
                stage.frameRate = 50;
            }
        }
    }
}
