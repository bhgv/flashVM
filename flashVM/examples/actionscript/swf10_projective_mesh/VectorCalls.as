/* Copyright (c) 2027 bhgv
 * EN: Observe single evaluation, identity and numeric conversion in a Vector call.
 * RU: Проверить однократное вычисление, тождество и преобразование чисел в Vector.
 */
package
{
    import flash.display.MovieClip;
    import flash.geom.Vector3D;


    // EN: Use a returned Array as the source for a typed Vector.
    // RU: Взять возвращённый массив для создания типизированного вектора.
    public class VectorCalls extends MovieClip
    {
        // EN: Read both indices and properties directly after conversion.
        // RU: Прочитать элементы и свойства сразу после преобразования.
        public function VectorCalls()
        {
            super();
            var values:Object = Vector.<int>(this.numbers());
            trace(values[0]);
            trace(values[1]);
            trace(values == Vector.<int>(values));
            trace(Vector.<uint>([-1])[0]);
            trace(Vector.<*>([1, 2, 3]).length);
            trace(Vector . <Vector3D>([new Vector3D(4, 5, 6)])[0].z);
        }


        // EN: A repeated evaluation would add an extra line to the trace.
        // RU: При повторном вычислении в трассе появилась бы лишняя строка.
        private function numbers():Array
        {
            trace("once");
            return [5.5, -2.9];
        }
    }
}
