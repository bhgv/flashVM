/* Copyright (c) 2026 bhgv
 * EN: Give the external compiler Ref signatures. The film uses the native class.
 * RU: Предоставить внешнему компилятору сигнатуры Ref. Фильм использует нативный класс.
 */
package flashvm {
    public final class Ref {
        // EN: Declare a cell constructor. RU: Объявить конструктор ячейки.
        public function Ref(value:*) {
        }

        // EN: Declare a cell read. RU: Объявить чтение ячейки.
        public function get value():* {
            return undefined;
        }

        // EN: Declare a cell write. RU: Объявить запись в ячейку.
        public function set value(next:*):void {
        }
    }
}
