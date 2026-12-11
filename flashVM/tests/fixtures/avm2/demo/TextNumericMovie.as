// Copyright (c) 2026 bhgv
// EN: Exercise SWF 9 text and Math through ordinary Flex ABC.
// RU: Проверить строки и Math в обычном ABC от Flex для SWF 9.
package demo
{
    import flash.display.MovieClip;

    public class TextNumericMovie extends MovieClip
    {
        // EN: Use runtime values, including surrogate pairs and embedded NUL.
        // RU: Использовать значения времени исполнения, в том числе пары и нулевой байт.
        public function TextNumericMovie()
        {
            var value:String = String.fromCharCode(65, 0, 0xd83d, 0xde42, 90);
            var dynamicValue:* = value;
            var method:String = "charCode" + "At";
            trace("units", value.length, value.charCodeAt(1), dynamicValue[method](2),
                value.slice(2, 4).length, value.charCodeAt(8) != value.charCodeAt(8));
            trace("ranges", value.substr(-1), "abcd".substring(3, 1),
                value.slice().length, "abcd".slice(-3, -1), "abcd".charAt());
            trace("search", value.indexOf(String.fromCharCode(0)), "ababa".lastIndexOf("ba", 2),
                "abcd".indexOf(""), "abcd".indexOf("x"));
            var parts:Array = "a::b::".split("::");
            trace("split", parts.length, parts.join("|"), "abc".split("", 2).join(":"),
                value.split(undefined)[0].length, value.split(undefined, 0).length);
            trace("case", "Яa".toLowerCase(), "яa".toUpperCase(), "x".concat(null, 4, undefined));
            trace("scalar", dynamicValue.scalarCount(), dynamicValue["scalarOffset"](3));
            var numberClass:* = Number;
            var intClass:* = int;
            var uintClass:* = uint;
            trace("constants", numberClass["MIN_VALUE"] > 0, intClass.MIN_VALUE, uintClass.MAX_VALUE,
                Math.PI > 3, 1 / numberClass.NEGATIVE_INFINITY == 0);
            var math:* = Math;
            trace("math", math["max"](-8, 3, 9), Math.min(7, 4, -4), Math.pow(2, 5),
                Math.sqrt(81), 1 / Math.round(-0.49), Math.max() == -Infinity, 1 / Math.min(0, -0.0));
            var ordered:NumericTextValue = new NumericTextValue();
            trace("coercion", math["max"](ordered, 7, ordered), ordered.calls, "x".concat(ordered), ordered.calls);
            var substring:Function = value.slice;
            var maximum:Function = math["max"];
            trace("functions", substring.length, substring.call(null, -1), maximum.apply(null, [8, 9, 10]));
            var random:Number = Math.random();
            trace("random", random >= 0 && random < 1);
        }
    }
}
