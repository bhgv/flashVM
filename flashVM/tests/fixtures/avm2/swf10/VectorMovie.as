// Copyright (c) 2026 bhgv
// EN: Independent Player 10 Vector smoke movie for ASC and Flex.
// RU: Независимая проверка Vector для Player 10 через ASC и Flex.
package
{
    import flash.display.MovieClip;
    import flash.utils.ByteArray;


    // EN: Exercise typed containers on the first frame.
    // RU: Проверить типизированные контейнеры в первом кадре.
    public class VectorMovie extends MovieClip
    {


        // EN: Use compiler-generated Multiname, TypeName and applytype in one frame.
        // RU: Использовать созданные компилятором Multiname, TypeName и applytype в одном кадре.
        public function VectorMovie()
        {
            super();
            var v:Vector.<int> = new Vector.<int>();
            v.push(2, 4, 6);
            trace("values", v.length, v[0], v[1], v[2]);
            trace("delete", delete v[0], v[0]);
            trace("slice", v.slice(1).join("|"));
            trace("reverse", v.reverse().join("|"));
            trace("search", v.indexOf(4), v.lastIndexOf(2));
            trace("filter", v.filter(above).join("|"));
            trace("map", v["map"](plusIndex).join("|"));
            trace("after", v.join("|"));
            var numbers:Vector.<Number> = Vector.<Number>(v);
            numbers[0] = 2.5;
            trace("convert", numbers.join("|"), numbers is Vector.<Number>, v[0]);
            var ids:Vector.<uint> = new Vector.<uint>(1, true);
            ids[0] = uint(-1);
            trace("uint", ids[0], ids.fixed);
            var objects:Vector.<Object> = new Vector.<Object>(1);
            objects[0] = { score: 9 };
            var any:Vector.<*> = new Vector.<*>();
            any.push(objects[0], "ok");
            trace("objects", any[0].score, any[1]);
            var removed:Vector.<int> = v.splice(1, 1, 3, 5);
            trace("splice", removed.join("|"), v.join("|"));
            v.sort(Array.NUMERIC);
            trace("sort", v.join("|"));
            var wire:ByteArray = new ByteArray();
            wire.writeObject(v);
            wire.position = 0;
            var copy:Vector.<int> = wire.readObject() as Vector.<int>;
            trace("amf", copy.join("|"), copy === v);
        }


        // EN: A typed callback with a Vector parameter. / RU: Обработчик с параметром Vector.
        private function above(value:int, index:int, source:Vector.<int>):Boolean
        {
            return value > 2;
        }


        // EN: Let the result vector convert Number to int. / RU: Результат Vector приводит Number к int.
        private function plusIndex(value:int, index:int, source:Vector.<int>):Number
        {
            return value + index + 0.5;
        }
    }
}
