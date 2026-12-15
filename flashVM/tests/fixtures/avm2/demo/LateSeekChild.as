// Copyright (c) 2026 bhgv
// EN: Trace the first frame script of a newly placed authored MovieClip.
// RU: Отметить первый кадровый скрипт нового авторского MovieClip.
package demo
{
    import flash.display.MovieClip;

    public final class LateSeekChild extends MovieClip
    {
        // EN: Register the first-frame script during construction of the placed symbol.
        // RU: Зарегистрировать скрипт первого кадра в конструкторе размещённого символа.
        public function LateSeekChild()
        {
            trace("child constructed");
            addFrameScript(0, first);
        }


        // EN: Mark entry into the authored child rather than construction alone.
        // RU: Отметить вход в кадр авторского потомка после вызова конструктора.
        private function first():void
        {
            trace("child frame", currentFrame);
        }
    }
}
