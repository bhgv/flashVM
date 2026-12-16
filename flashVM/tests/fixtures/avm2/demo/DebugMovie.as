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

        public const debugGuard:int = 7; // Read by the breakpoint. / Читается в условии остановки.


        // EN: Detect execution of a getter during debugger inspection.
        // RU: Обнаружить запуск геттера из условия остановки.
        public function get debugGetter():int
        {
            trace("getter called by debugger");
            return 1;
        }
    }
}
