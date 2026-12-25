// Copyright (c) 2026 bhgv
// EN: Compile nested Vector types with ASC in both optimization modes.
// RU: Скомпилировать вложенные типы Vector в двух режимах оптимизации ASC.
package
{
    import flash.display.MovieClip;
    import flash.geom.Vector3D;
    import flash.utils.getQualifiedClassName;


    // EN: Keep an explicitly typed slot and method signature in the ABC.
    // RU: Сохранить явно типизированный слот и сигнатуру метода в ABC.
    public class NestedVectorMovie extends MovieClip
    {
        private var rows:Vector.<Vector.<int>>;


        // EN: Check both class identity and identity of shared inner rows.
        // RU: Проверить идентичность классов и общих внутренних строк.
        public function NestedVectorMovie()
        {
            super();
            trace("default", rows === null);
            rows = new Vector.<Vector.<int>>(2);
            trace("empty", rows[0] === null, rows[1] === null);
            var row:Vector.<int> = new Vector.<int>();
            row.push(7, 8);
            rows[0] = row;
            rows[1] = row;
            trace("type", getQualifiedClassName(rows), rows is Vector.<Vector.<int>>);
            var raw:* = rows;
            trace("cast", (raw as Vector.<Vector.<uint>>) === null,
                (raw as Vector.<Vector.<int>>) === rows, Vector.<Vector.<int>>(raw) === rows);
            var shallow:Vector.<Vector.<int>> = copy(rows);
            shallow[0][0] = 9;
            trace("copy", shallow !== rows, shallow[0] === shallow[1], rows[1][0]);
            trace("find", rows.indexOf(row), rows.lastIndexOf(row), rows.indexOf(new Vector.<int>()));
            for each (var item:Vector.<int> in rows)
            {
                trace("each", item === row, item[0], item[1]);
            }
            var other:Vector.<Vector.<uint>> = new Vector.<Vector.<uint>>();
            other.push(new Vector.<uint>(1));
            try
            {
                raw[0] = other[0];
            }
            catch (e:TypeError)
            {
                trace("coercion", e.errorID, raw[0] === row);
            }
            var numbers:Vector.<Vector.<Number>> = Vector.<Vector.<Number>>([new Vector.<Number>(1)]);
            trace("numeric", other[0][0], numbers[0][0], raw is Vector.<Vector.<Number>>);
            var objects:Vector.<Vector.<Object>> = new Vector.<Vector.<Object>>(1, true);
            objects[0] = new Vector.<Object>(1);
            var wild:Vector.<Vector.<*>> = new Vector.<Vector.<*>>(1);
            wild[0] = new Vector.<*>();
            wild[0].push("kept");
            trace("objects", objects.fixed, objects[0][0] === null, wild[0][0], raw is Vector.<Vector.<*>>);
            var points:Vector.<Vector.<Vector3D>> = new Vector.<Vector.<Vector3D>>(1);
            points[0] = new Vector.<Vector3D>();
            points[0].push(new Vector3D(3, 4));
            trace("spatial", points[0][0].length, getQualifiedClassName(points));
        }


        // EN: Make a shallow copy. / RU: Сделать поверхностную копию.
        private function copy(source:Vector.<Vector.<int>>):Vector.<Vector.<int>>
        {
            return source.slice();
        }
    }
}
