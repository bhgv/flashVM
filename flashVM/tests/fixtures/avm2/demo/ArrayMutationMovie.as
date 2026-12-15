// Copyright (c) 2026 bhgv
// EN: Compare sealed Array operations with an ordinary sparse Array.
// RU: Сравнить операции запечатанного Array с обычным разреженным Array.
package demo
{
    import flash.display.MovieClip;

    public class ArrayMutationMovie extends MovieClip
    {

        // EN: Exercise both Array constructor forms and a dynamic subclass.
        // RU: Проверить обе формы конструктора Array и динамический подкласс.
        public function ArrayMutationMovie()
        {
            probe("packed", function():Array { return new SealedPacked(3, 5); });
            probe("capacity", function():Array { return new SealedCapacity(3); });
            probe("empty", function():Array { return new SealedCapacity(0); });
            probe("dynamic", function():Array { return new DynamicCapacity(3); });
        }


        // EN: Give each labelled operation a fresh Array from the supplied constructor closure.
        // RU: Использовать новый Array из переданного замыкания для каждой операции.
        private function probe(label:String, fresh:Function):void
        {
            trace(label);
            var a:Array;
            a = fresh();
            run("length", a, function(v:Array):* { return v.length; });
            a = fresh();
            run("own", a, function(v:Array):* { return v.hasOwnProperty("0"); });
            a = fresh();
            run("set length 8", a, function(v:Array):* { v.length = 8; return v.length; });
            a = fresh();
            run("set length 0", a, function(v:Array):* { v["length"] = 0; return v.pop(); });
            a = fresh();
            run("set length uint max", a, function(v:Array):* { v.length = uint.MAX_VALUE; return v.length; });
            a = fresh();
            run("read 0", a, function(v:Array):* { return v[0]; });
            a = fresh();
            run("write named 0", a, function(v:Array):* { v["0"] = 9; return "ok"; });
            a = fresh(); numericWrite(a, 2);
            a = fresh();
            run("delete 0", a, function(v:Array):* { return delete v[0]; });
            a = fresh();
            run("push", a, function(v:Array):* { return v.push(7, 9); });
            a = fresh();
            run("pop", a, function(v:Array):* { return v.pop(); });
            a = fresh();
            run("pop push", a, function(v:Array):* { v.pop(); return v.push(7); });
            a = fresh();
            run("shift", a, function(v:Array):* { return v.shift(); });
            a = fresh();
            run("unshift", a, function(v:Array):* { return v.unshift(7, 9); });
            a = fresh();
            run("reverse", a, function(v:Array):* { return v.reverse() === v; });
            a = fresh();
            run("slice", a, function(v:Array):* { return "[" + v.slice(0, 3).join(",") + "]"; });
            a = fresh();
            run("splice delete", a, function(v:Array):* { return "[" + v.splice(0, 1).join(",") + "]"; });
            a = fresh();
            run("splice insert", a, function(v:Array):* { return "[" + v.splice(0, 0, 9).join(",") + "]"; });
            a = fresh();
            run("splice replace", a, function(v:Array):* { return "[" + v.splice(1, 1, 8).join(",") + "]"; });
            a = fresh();
            run("concat", a, function(v:Array):* { return "[" + v.concat(7).join(",") + "]"; });
            a = fresh();
            run("concat other", a, function(v:Array):* { return "[" + [4].concat(v).join(",") + "]"; });
            a = fresh();
            run("sort", a, function(v:Array):* { return v.sort(Array.DESCENDING) === v; });
            a = fresh();
            run("sortOn", a, function(v:Array):* { return v.sortOn("value") === v; });
            a = fresh();
            run("locale", a, function(v:Array):* { return "[" + v.toLocaleString() + "]"; });
        }


        // EN: Write through a native index and inspect the dense slot through pop.
        // RU: Записать нативный индекс и проверить скрытый элемент через pop.
        private function numericWrite(values:Array, index:uint):void
        {
            values[index] = 9;
            trace("write numeric", values.length, values.pop());
        }


        // EN: Report the operation's result or AS3 error and the Array's resulting length.
        // RU: Вывести результат или ошибку AS3 и итоговую длину Array.
        private function run(label:String, values:Array, operation:Function):void
        {
            try
            {
                var out:* = operation(values);
                trace(label, out, "length", values.length);
            }
            catch (error:Error)
            {
                trace(label, "error", error.errorID, "length", values.length);
            }
        }
    }
}

final class SealedPacked extends Array
{
    // EN: Forward two elements to Array. RU: Передать Array два элемента.
    public function SealedPacked(x:int, y:int)
    {
        super(x, y);
    }
}
final class SealedCapacity extends Array
{
    // EN: Forward a length to the sealed base. RU: Передать длину запечатанной базе.
    public function SealedCapacity(n:uint)
    {
        super(n);
    }
}
dynamic final class DynamicCapacity extends Array
{
    // EN: Forward a length to the dynamic base. RU: Передать длину динамической базе.
    public function DynamicCapacity(n:uint)
    {
        super(n);
    }
}
