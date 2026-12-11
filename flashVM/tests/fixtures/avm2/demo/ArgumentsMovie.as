/* Copyright (c) 2026 bhgv
 * EN: Check the real AS3 arguments Array and its bound callee in SWF 9.
 * RU: Проверить массив arguments и его привязанный callee в SWF 9.
 */
package demo {
    import flash.display.MovieClip;

    public class ArgumentsMovie extends MovieClip {
        private var runs:int = 0;

        // EN: Exercise bound instance and static methods, constructor and optional arguments.
        // RU: Проверить привязанные методы, статический метод, конструктор и значения по умолчанию.
        public function ArgumentsMovie() {
            trace("constructor", arguments.length, arguments.callee is Function, typeof arguments.callee);
            var bound:Function = report;
            bound.call(null, "4", "extra");
            bound.apply({runs: 88}, []);
            bound.call(null, 7, false, 32);

            var twice:Function = recursive;
            trace("recurse", twice.call(null, 3));
            var staticBound:Function = staticReport;
            trace("static", staticReport(9), staticBound.apply(null, [12, 14]));
            var packageClosure:Function = argumentFactory(20);
            var classClosure:Function = makeClosure(30);
            trace("closures", packageClosure.call({bias: 5}, 2), classClosure.call({bias: 7}, 4));
            var convert:* = int;
            var input:* = "4294967295";
            var converted:* = convert(input);
            var nothing:* = null;
            trace("types", converted, converted is int, converted is uint, converted is Number,
                  typeof converted, typeof nothing, typeof undefined);
            trace("globals", NaN !== NaN, Infinity > 1000, typeof Infinity);
            trace("scalar", uint("-1"), new Number("2.5"), new Number(), Boolean(0), String(null),
                  new String() === "");
        }

        // EN: Make a closure over offset and read its caller's explicit receiver.
        // RU: Захватить offset и прочитать явно заданного получателя замыкания.
        private function makeClosure(offset:int):Function {
            return function(argument:int):int {
                // EN: Combine the captured offset, this.bias and the actual argument.
                // RU: Сложить захваченное смещение, this.bias и фактический аргумент.
                return offset + this.bias + arguments[0];
            };
        }

        // EN: Inspect supplied arguments, verify coercion, and enumerate numeric entries.
        // RU: Проверить фактические аргументы, приведение типов и перечисление числовых записей.
        private function report(number:int = 8):void {
            runs++;
            var keys:int = 0;
            for (var key:String in arguments) {
                keys++;
            }
            trace("actual", runs, number, arguments.length, arguments[0],
                  arguments[0] === number, arguments[1], keys, arguments.callee === report);
        }

        // EN: Invoke the same bound method via arguments.callee at each recursion level.
        // RU: Вызывать тот же привязанный метод через arguments.callee на каждом уровне.
        private function recursive(level:int):int {
            if (level == 0) {
                return runs;
            }
            var previous:int = arguments.callee(level - 1);
            return previous + 1;
        }

        // EN: Capture the class as the receiver of the static callee.
        // RU: Проверить класс-получатель статического callee.
        private static function staticReport(value:int):String {
            return value + "/" + arguments.length + "/" + (arguments.callee === staticReport);
        }
    }
}
