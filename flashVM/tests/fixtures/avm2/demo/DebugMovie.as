/* Copyright (c) 2026 bhgv
 * EN: Keep a caller and a live local observable at a nested breakpoint.
 * RU: Сохранить вызывающий кадр и живую локальную переменную для вложенной остановки.
 */
package demo
{
    import flash.display.Sprite;

    public class DebugMovie extends Sprite
    {
        public function DebugMovie()
        {
            var value:Number = inspect(6);
            trace("debug " + value);
            fault();
        }

        private function inspect(input:Number):Number
        {
            var doubled:Number = input * 2;
            return doubled;
        }

        private function fault():void
        {
            throw new Error("debug fixture");
        }
    }
}
