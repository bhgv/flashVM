/* Copyright (c) 2026 bhgv
 * EN: Exercise SWF 9 object coercion, constructors and exception propagation.
 * RU: Проверить преобразования объектов, конструкторы и исключения SWF 9.
 */
package demo {
    import flash.display.MovieClip;

    public class PrimitiveMovie extends MovieClip {
        // EN: Compare numeric, string and strict-identity paths plus the callback order.
        // RU: Сверить числовой, строковый и строгий пути и порядок вызовов.
        public function PrimitiveMovie() {
            var log:Array = [];
            var a:* = new PrimitiveProbe(log, "a", 9);
            var b:* = new PrimitiveProbe(log, "b", 4);
            trace("number", a + b, a - b, a > b, a == 9, a === 9, -b, int(a), Number(b));
            trace("text", String(b), a, Boolean(a), "v=" + a, log.join("|"));

            var value:* = {valueOf: returnSelf, toString: returnText};
            var count:* = {valueOf: returnFour, toString: returnSelf};
            trace("fallback", value + "!", String(count), value < "z");
            trace("default", String(new PrimitivePlain()), String({}), String([1, 2]), isNaNNumber(Number({})));

            var raw:* = new Object();
            raw.item = 42;
            var identity:* = Object;
            trace("Object", raw.item, identity(a) === a, Object(7) === 7, a is Object);

            var failed:* = {valueOf: returnSelf, toString: returnSelf};
            var uncallable:* = {valueOf: 8};
            var tries:* = {valueOf: throwRange, toString: returnText};
            try {
                trace(Number(failed));
            } catch (badPrimitive:TypeError) {
                trace("coercion error", badPrimitive.errorID);
            }
            try {
                trace(Number(uncallable));
            } catch (badMember:TypeError) {
                trace("member error", badMember.errorID);
            }
            try {
                trace(Number(tries));
            } catch (thrown:RangeError) {
                trace("nested error", thrown.errorID);
            }
        }

        // EN: Check that the implicit numeric conversion of an ordinary object is NaN.
        // RU: Проверить, что числовое преобразование обычного объекта даёт NaN.
        private function isNaNNumber(value:Number):Boolean {
            return value !== value;
        }

        // EN: Return an object so conversion attempts its second method.
        // RU: Вернуть объект, чтобы преобразование вызвало второй метод.
        private function returnSelf():Object {
            return {};
        }

        // EN: Provide a string for numeric-hint fallback and comparison.
        // RU: Вернуть строку для запасного числового преобразования и сравнения.
        private function returnText():String {
            return "text";
        }

        // EN: Provide a number for string-hint fallback.
        // RU: Вернуть число для запасного строкового преобразования.
        private function returnFour():Number {
            return 4;
        }

        // EN: Report the authored exception before fallback can run.
        // RU: Выдать авторское исключение до вызова запасного метода.
        private function throwRange():Object {
            throw new RangeError("conversion", 17);
        }
    }
}
