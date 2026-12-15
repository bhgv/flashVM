/* Copyright (c) 2026 bhgv
 * EN: Exercise SWF 9 rest parameters and Function member dispatch.
 * RU: Проверить параметры rest и вызов методов Function в SWF 9.
 */
package demo {
    import flash.display.MovieClip;
    import flash.events.Event;

    public class VariadicMovie extends MovieClip {
        private var base:int = 10;

        // EN: Exercise rest locals, binding, sparse lists and typed catches.
        // RU: Проверить rest, привязку получателя, пропуски и типизированный catch.
        public function VariadicMovie() {
            trace("direct", collect(), collect(4, 17), collect(5, 6, 9));
            var bound:Function = collect;
            trace("bound", bound.length, bound.call({base: 90}, 3, 5), bound.apply(null, [8, 2, 4]),
                  bound.apply(null, null));
            var sparse:Array = [4, 0, 12];
            delete sparse[1];
            trace("sparse", bound.apply(null, sparse));
            var make:Function = retain;
            var first:Array = make(9);
            var second:Array = make(11);
            trace("separate", first.length, first[0], second[0], first !== second);
            try {
                bound.apply(null, {});
            } catch (wrong:TypeError) {
                trace("bad apply", wrong.errorID);
            }
            try {
                var required:Function = requireOne;
                required.apply(null, []);
            } catch (missing:ArgumentError) {
                trace("bad arity", missing.errorID);
            }
            var child:VariadicChild = new VariadicChild(1, 2, 3);
            trace("super", child.items.join("|"));
            checkClosures();
        }

        // EN: Distinguish unchecked closures from typed closures and bound methods.
        // RU: Различить замыкания без проверки арности, типизированные замыкания и связанные методы.
        private function checkClosures():void {
            var zero:Function = function():void { trace("zero listener"); };
            addEventListener("customArity", zero);
            dispatchEvent(new Event("customArity"));
            removeEventListener("customArity", zero);

            var untyped:Function = function(value:*):* { return value; };
            trace("unchecked", untyped(), untyped(4, 17));

            var typed:Function = function(value:int):int { return value; };
            try {
                typed(4, 17);
            } catch (wrong:ArgumentError) {
                trace("typed closure arity", wrong.errorID);
            }
            try {
                var required:Function = requireOne;
                required(4, 17);
            } catch (surplus:ArgumentError) {
                trace("bound method arity", surplus.errorID);
            }
        }

        // EN: Require one argument so an empty apply list produces an ArgumentError.
        // RU: Потребовать аргумент, чтобы пустой список apply вызвал ArgumentError.
        private function requireOne(value:int):int {
            return value;
        }

        // EN: Return this invocation's fresh rest array.
        // RU: Вернуть отдельный массив rest этого вызова.
        private function retain(...values):Array {
            return values;
        }

        // EN: Check optional default, a bound receiver and the precise rest slice.
        // RU: Проверить значение по умолчанию, привязанного получателя и состав rest.
        private function collect(start:int = 2, ...tail):String {
            return (base + start) + "/" + tail.length + "/" + tail[0];
        }
    }
}
