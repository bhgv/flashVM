// Copyright (c) 2026 bhgv
// EN: Sound does not generate data in SWF 9 or with a non-streaming host.
// RU: Sound не генерирует данные в SWF 9 или без потокового хоста.
package
{
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.media.Sound;


    public final class SoundDynamicGateMovie extends MovieClip
    {
        // EN: Install a literal subscription without naming the SWF 10 class.
        // RU: Подписаться по строке, не ссылаясь на класс SWF 10.
        public function SoundDynamicGateMovie()
        {
            super();
            var sound:Sound = new Sound();
            sound.addEventListener("sampleData", unexpected);
            trace("unavailable", sound.play() == null);
        }


        // EN: Any automatic delivery is a gate failure.
        // RU: Любая автоматическая доставка нарушает допуск.
        private function unexpected(event:Event):void
        {
            trace("unexpected", event.type);
        }
    }
}
