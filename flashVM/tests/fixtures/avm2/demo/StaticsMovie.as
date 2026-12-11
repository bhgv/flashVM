// Copyright (c) 2026 bhgv
// EN: Run class initialization and bound static calls from a Flash Player 9 document.
// RU: Запустить инициализацию классов и связанные статические вызовы из документа Flash Player 9.
package demo
{
    import demo.derived.DerivedStatics;
    import flash.display.MovieClip;

    public class StaticsMovie extends MovieClip
    {
        // EN: Verify named access, slot ownership, static lexical scope and captured receiver.
        // RU: Проверить имена, владельцев слотов, лексическую область и захваченного получателя.
        public function StaticsMovie()
        {
            trace("static start", StaticState.limit, StaticState.current, StaticState.marker.own());
            StaticState.current = 22;
            var frozen:Function = StaticState.advance;
            trace("static call", frozen(), StaticState.saved(4), DerivedStatics.raise(), StaticState.current);
            trace("static owner", StaticState.shared, DerivedStatics.shared, StaticState.marker.own());
            var dynamicClass:* = StaticState;
            var key:String = "shared";
            dynamicClass[key] = 18;
            trace("static key", dynamicClass[key], StaticState.marker.own());

            try
            {
                trace(BrokenStatics.value);
            }
            catch (problem:Error)
            {
                trace("static failure", problem.message);
            }
            trace("static unpublished", BrokenStatics === null);
        }
    }
}
