// Copyright (c) 2026 bhgv
// EN: Exercise Player 9 math, counted strings, primitives and Array traversal.
// RU: Проверить математику, строки с длиной, примитивы и обход Array в Player 9.
package demo
{
    import flash.display.Sprite;


    public final class Player9PrimitiveMembersMovie extends Sprite
    {
        // EN: Produce independent traces for numeric, string and Array behavior.
        // RU: Получить независимые трассы для чисел, строк и Array.
        public function Player9PrimitiveMembersMovie()
        {
            math();
            strings();
            numbers();
            arrays();
        }


        // EN: Compare transcendental results with a tolerance that permits libm rounding.
        // RU: Сравнить трансцендентные результаты с допуском на округление libm.
        private function near(value:Number, expected:Number):Boolean
        {
            return Math.abs(value - expected) < 1e-12;
        }


        // EN: Check standard Math values, extrema, exceptional operands and detached invocation.
        // RU: Проверить значения Math, экстремумы, особые аргументы и вызов сохранённого метода.
        private function math():void
        {
            trace("integer", Math.abs(-7), Math.ceil(-1.25), Math.floor(-1.25),
                Math.round(-1.5), 1 / Math.round(-0.25), Math.sqrt(81), Math.pow(3, 4));
            trace("angles", near(Math.acos(0), Math.PI / 2), near(Math.asin(0.5), Math.PI / 6),
                near(Math.atan(1), Math.PI / 4), near(Math.atan2(1, -1), 3 * Math.PI / 4),
                near(Math.sin(Math.PI / 6), 0.5), near(Math.cos(Math.PI / 3), 0.5), near(Math.tan(Math.PI / 4), 1));
            trace("exp", near(Math.exp(1), Math.E), near(Math.log(Math.E), 1),
                isNaN(Math.sqrt(-1)), isNaN(Math.pow(-1, Infinity)), Math.pow(NaN, 0));
            trace("bounds", Math.min(7, -4, 3), Math.max(-3, 1, 0), Math.min(), Math.max(),
                isNaN(Math.max(2, NaN, 4)), 1 / Math.min(0, -0.0), 1 / Math.max(-0.0, 0));
            var random:Number = Math.random();
            var power:Function = Math.pow;
            trace("function", random >= 0 && random < 1, power(2, 10), power.length);
        }


        // EN: Check UTF-16 indices, embedded NUL, slicing conventions and counted case conversions.
        // RU: Проверить индексы UTF-16, нулевой символ, вырезание и регистр строк с длиной.
        private function strings():void
        {
            var text:String = String.fromCharCode(65, 0xd83d, 0xde00, 0, 66);
            trace("units", text.length, text.charCodeAt(1), text.charCodeAt(2), text.charCodeAt(3),
                text.charAt(4), text.charAt(9).length, isNaN(text.charCodeAt(9)));
            trace("find", text.indexOf("\u0000"), text.indexOf("B", 5), "ababa".lastIndexOf("ba"),
                "ababa".lastIndexOf("ba", 2), text.indexOf("", 10));
            trace("ranges", "abcdef".slice(-4, -1), "abcdef".substr(-3, 2),
                "abcdef".substring(4, 2), "abcdef".slice(4, 2).length, text.slice(1, 3).length);
            var word:String = new String("aBz");
            trace("string", word.concat("!", 3), word.toLowerCase(), word.toUpperCase(),
                word.toString() === word.valueOf(), word.valueOf() === "aBz");
        }


        // EN: Observe distinct Number, int and uint operations on their typed receivers.
        // RU: Проверить операции Number, int и uint на соответствующих типизированных получателях.
        private function numbers():void
        {
            var value:Number = new Number("255");
            var signed:int = int(4294967295);
            var unsigned:uint = uint(-1);
            trace("number", value.valueOf(), value.toString(16), signed.valueOf(), signed.toString(2),
                unsigned.valueOf(), unsigned.toString(16));
            var flag:Boolean = new Boolean("false");
            trace("boolean", flag, Boolean(0), Boolean(new Object()), flag.toString(), flag.valueOf() === true);
            var key:String = "toString";
            var describe:Function = false[key];
            trace("boolean method", describe(), describe.length);
        }


        // EN: Check strict search, callback parameters, receiver binding and early exit.
        // RU: Проверить строгий поиск, параметры и получателя колбэка и ранний выход.
        private function arrays():void
        {
            var values:Array = new Array(3, "3", 5, 3);
            trace("array search", values.indexOf(3, 1), values.indexOf("3"), values.indexOf(5, -2),
                values.lastIndexOf(3), values.lastIndexOf(3, -2), values.indexOf(true));

            var seen:Array = [];
            var limit:Object = {value: 4};
            var predicate:Function = function(value:*, index:int, source:Array):Boolean
            {
                seen.push(index);
                return source === values && value is int && value < this.value;
            };
            var all:Boolean = values.every(predicate, limit);
            trace("array every", all, seen.join(","));
            seen.length = 0;
            var any:Boolean = values.some(predicate, limit);
            trace("array some", any, seen.join(","));

            seen.length = 0;
            var selected:Array = values.filter(predicate, limit);
            trace("array filter", selected.length, selected.join(","), seen.join(","), selected !== values);
            var mapped:Array = values.map(function(value:*, index:int, source:Array):String
            {
                return (source === values) + ":" + index + ":" + (value is String ? "s" : "n") + value;
            });
            trace("array map", mapped.join(","), mapped !== values);
            seen.length = 0;
            values.forEach(function(value:*, index:int, source:Array):void
            {
                seen.push(source === values && value === values[index] ? index : -1);
            });
            trace("array forEach", seen.join(","), values.join(","));
        }
    }
}
