/* Copyright (c) 2027 bhgv
 * EN: Compile and execute two explicitly published CAD instances from AS3.
 * RU: Скомпилировать и выполнить два явно опубликованных экземпляра CAD из AS3.
 */
package {
    import flash.display.Sprite;
    import flashvm.Extensions;

    public class CadNamespaceMovie extends Sprite {


        /* EN: Exercise separate state and exact volume via Object members.
         * RU: Проверить отдельные состояния и точный объём через члены Object. */
        public function CadNamespaceMovie() {
            var CAD:Object = Extensions.CAD;
            var other:Object = Extensions.OtherCAD;
            var a:String = CAD.box(10, 10, 10);
            var b:String = other.box(5, 5, 5);
            trace(CAD.volume(a));
            trace(other.volume(b));
            CAD.clear();
            trace(other.volume(b));
            other.clear();
        }
    }
}
