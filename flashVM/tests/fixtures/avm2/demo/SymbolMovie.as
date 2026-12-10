// Copyright (c) 2026 bhgv
// EN: Compare two authored placements and one script-created instance of Badge.
// RU: Сравнить два авторских размещения и созданный скриптом экземпляр Badge.
package demo {
    import flash.display.MovieClip;

    public final class SymbolMovie extends MovieClip {
        // EN: Read both prepared children and construct another clip from the same symbol.
        // RU: Прочитать обоих подготовленных потомков и создать клип из того же символа.
        public function SymbolMovie() {
            super();
            var first:* = getChildByName("first");
            var second:* = getChildByName("second");
            first.counter += 10;
            trace("placed", first.counter, second.counter);
            var badge:* = new Badge();
            badge.counter += 2;
            trace("detached", badge.increment(4), badge.totalFrames, second.counter);
        }
    }
}
