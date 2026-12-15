// Copyright (c) 2026 bhgv
// EN: Compare public element traversal and native pop/push on sealed Arrays.
// RU: Сравнить открытый обход элементов и нативные pop/push у запечатанных Array.
package demo
{
    import flash.display.MovieClip;

    public class SealedArrayMovie extends MovieClip
    {
        public function SealedArrayMovie()
        {
            sample(new Packed());
            sample(new Empty());
        }


        private function sample(values:Array):void
        {
            trace("start", values.length);
            try { trace("join", "[" + values.join(",") + "]"); }
            catch (error:Error) { trace("join error", error.errorID); }
            try { trace("toString", "[" + values.toString() + "]"); }
            catch (error:Error) { trace("toString error", error.errorID); }
            try { trace("indexOf", values.indexOf(3)); }
            catch (error:Error) { trace("indexOf error", error.errorID); }
            try
            {
                values.forEach(function(value:*, index:int, array:Array):void { trace("item", value, index); });
                trace("each ok");
            }
            catch (error:Error) { trace("each error", error.errorID); }
            trace("pop", values.pop(), values.length);
            trace("push", values.push(9), values.length);
        }
    }
}

final class Packed extends Array
{
    public function Packed() { super(3, 5); }
}

final class Empty extends Array
{
    public function Empty() { super(); }
}
