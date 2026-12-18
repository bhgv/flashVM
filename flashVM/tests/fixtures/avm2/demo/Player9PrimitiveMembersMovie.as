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
            formatting();
            constructorLengths();
            arrays();
            errorMessages();
            nonCallable();
        }


        // EN: Check direct calls and named and computed calls to a non-function.
        // RU: Проверить прямой, именованный и вычисляемый вызов значения без функции.
        private function nonCallable():void
        {
            var argumentsToCall:Array = [8, null, undefined, {}];
            for each (var candidate:* in argumentsToCall)
            {
                try
                {
                    candidate();
                    trace("direct call returned");
                }
                catch (error:TypeError)
                {
                    trace("direct call", typeof candidate, error.errorID);
                }
            }
            var owner:Object = { work: 8 };
            var key:String = "work";
            try
            {
                owner.work();
                trace("named call returned");
            }
            catch (named:TypeError)
            {
                trace("named call", named.errorID);
            }
            try
            {
                owner[key]();
                trace("computed call returned");
            }
            catch (computed:TypeError)
            {
                trace("computed call", computed.errorID);
            }
        }


        // EN: Check both error utilities and construction of the selected exception type.
        // RU: Проверить обе функции Error и создание заданного типа исключения.
        private function errorMessages():void
        {
            var service:Object = Error;
            var template:String = service.getErrorMessage(1034);
            trace("error templates", service.getErrorMessage(-1), service.getErrorMessage(9999),
                template.indexOf("Error #1034: ") == 0, template.indexOf("%1") >= 0, template.indexOf("%2") >= 0);
            try
            {
                service.throwError(TypeError, 1034, "left%2", null);
            }
            catch (converted:TypeError)
            {
                trace("error substituted", converted.errorID, converted.message.indexOf("left%2 to null") >= 0);
            }
            var fire:Function = service.throwError;
            try
            {
                fire(RangeError, 9999);
            }
            catch (unknown:RangeError)
            {
                trace("error detached", unknown.errorID, unknown.message);
            }
            try
            {
                fire(null, 1009);
            }
            catch (invalid:TypeError)
            {
                trace("error invalid class", invalid.errorID);
            }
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
            trace("locale case", "ЁжA\u0000".toLocaleLowerCase() === "ёжa\u0000",
                "ЁжA\u0000".toLocaleUpperCase() === "ЁЖA\u0000");
            trace("locale utf16", "a".localeCompare("z"), "Zoo".localeCompare("zoo"),
                "😀".localeCompare("a"), "a\u0000c".localeCompare("a\u0000a"), "abc".localeCompare("abc"));
            trace("locale prefix", "abcd".localeCompare("abc"), "a".localeCompare("ab"), "".localeCompare("a"),
                "a".localeCompare(""));
            var collate:Function = "word".localeCompare;
            trace("locale arguments", collate(null), collate(undefined), collate(), "".localeCompare(null),
                "3"["locale" + "Compare"](3), collate.length);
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


        // EN: Verify digits, carry across the decimal point, signed and unsigned receivers and RangeError.
        // RU: Сверить цифры, перенос через десятичную точку, знаковый и беззнаковый типы и RangeError.
        private function formatting():void
        {
            var n:Number = 2.5;
            var negative:Number = -2.5;
            var fraction:Number = 0.0000001234;
            var below:Number = 0.125;
            var signed:int = -950;
            var unsigned:uint = 4294967295;
            trace("fixed", n.toFixed(0), negative.toFixed(0), below.toFixed(2), n.toFixed(20));
            trace("exponent", signed.toExponential(1), unsigned.toExponential(3), n.toExponential(2));
            trace("precision", fraction.toPrecision(3), n.toPrecision(3), signed.toPrecision(2), unsigned.toPrecision(4));
            trace("typed fixed", signed.toFixed(2), unsigned.toFixed(2));
            var ten:Number = 9.96875;
            var negativeZero:Number = -0.0;
            var small:Number = Number.MIN_VALUE;
            trace("carry", ten.toFixed(1), ten.toPrecision(2), ten.toExponential(1), negativeZero.toFixed(2));
            trace("extremes", small.toExponential(3), small.toFixed(20), Infinity.toExponential(2),
                NaN.toPrecision(2));
            var failures:int = 0;
            try
            {
                n.toFixed(21);
            }
            catch (fixedError:RangeError)
            {
                failures += fixedError.errorID === 1002 ? 1 : 0;
            }
            try
            {
                n.toPrecision(0);
            }
            catch (precisionError:RangeError)
            {
                failures += precisionError.errorID === 1002 ? 1 : 0;
            }
            try
            {
                n.toExponential(-1);
            }
            catch (exponentError:RangeError)
            {
                failures += exponentError.errorID === 1002 ? 1 : 0;
            }
            trace("decimal ranges", failures);
        }


        // EN: Use dynamic reads to check constructor constants without Flex folding them.
        // RU: Прочитать константы динамически, чтобы Flex не подставлял их при сборке.
        private function constructorLengths():void
        {
            var constructors:Array = [Function, Number, int, uint, String];
            var lengths:Array = [];
            for each (var klass:Class in constructors)
            {
                lengths.push(klass["length"]);
            }
            trace("constructor lengths", lengths.join(","));
            try
            {
                constructors[0]["length"] = 7;
            }
            catch (error:ReferenceError)
            {
                trace("constant write", error.errorID);
            }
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
