/* Copyright (c) 2026 bhgv
 * EN: Override a method inherited through the base class's interfaces.
 * RU: Переопределить метод, унаследованный через интерфейсы базового класса.
 */
package demo {
    public class ScaledMeter extends BaseMeter {
        // EN: Double delta before adding it. RU: Удвоить delta перед прибавлением.
        override public function offset(delta:int):int {
            return measurement + 2 * delta;
        }
    }
}
