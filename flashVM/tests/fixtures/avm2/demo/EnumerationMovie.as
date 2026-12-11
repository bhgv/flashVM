// Copyright (c) 2026 bhgv
// EN: Exercise SWF 9 enumeration, sparse arrays and native Array construction.
// RU: Проверить перечисление SWF 9, разреженные массивы и нативный конструктор Array.
package demo {
    import flash.display.MovieClip;

    public class EnumerationMovie extends MovieClip {
        // EN: Use a native Array as a document constructor and a callable class.
        // RU: Использовать нативный Array как конструктор и вызываемый класс.
        public function EnumerationMovie() {
            var empty:Array = new Array();
            var sparse:Array = new Array(8);
            var dense:Array = new Array("q", 4, "r");
            var factory:* = Array;
            var indirect:Array = factory(3);
            sparse[2] = 4;
            sparse[6] = 10;
            sparse.extra = 1;
            var names:int = 0;
            var sum:int = 0;
            var count:int = 0;
            for (var key:String in sparse) {
                if (key == "2") names += 1;
                if (key == "6") names += 2;
                if (key == "extra") names += 4;
                count++;
            }
            for each (var number:int in sparse) {
                sum += number;
            }
            trace("array", empty.length, sparse.length, count, names, sum, indirect.length, dense.join("|"));
            trace("methods", dense.push(12), dense.pop(), dense.slice(1).join(":"));

            var value:* = new DynamicBag();
            value.fixed = 100;
            value.alpha = 2;
            value["a\u0000b"] = 3;
            var matched:int = 0;
            var total:int = 0;
            for (var field:String in value) {
                if (field == "alpha") matched += 1;
                if (field == "a\u0000b") matched += 2;
            }
            for each (var part:int in value) {
                total += part;
            }
            trace("instance", matched, total);

            var data:* = {x: 2, y: 7};
            var combinations:int = 0;
            for each (var item:int in data) {
                for each (var other:int in data) {
                    combinations += item * other;
                }
            }
            trace("nested", combinations);

            var changing:* = {x: 4, y: 8, z: 12};
            var visited:int = 0;
            for (var pending:String in changing) {
                visited++;
                delete changing.x;
                delete changing.y;
                delete changing.z;
            }
            var child:* = {own: 3};
            child.__proto__ = {inherited: 6};
            var lineage:int = 0;
            for each (var inherited:int in child) {
                lineage += inherited;
            }
            trace("changes", visited, lineage);

            var maximum:Array = new Array(4294967295);
            var error:uint = 0;
            try {
                var invalid:Array = Array(-1);
            } catch (range:RangeError) {
                error = range.errorID;
            }
            trace("length", maximum.length, error, ("0" in maximum), ("length" in maximum));

            var nothing:Object = null;
            var missing:int = 0;
            for each (var ignored:* in nothing) {
                missing++;
            }
            trace("empty", missing);
        }
    }
}
