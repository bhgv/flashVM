/* Copyright (c) 2026 bhgv
 * EN: Supply public members used by both concrete and interface calls.
 * RU: Реализовать открытые члены для прямых вызовов и вызовов через интерфейс.
 */
package demo {
    public class BaseMeter implements IMeter {
        private var reading:int = 5; // EN/RU: Stored measurement / сохранённое измерение.

        // EN: Return the current value plus delta. RU: Вернуть значение со смещением delta.
        public function offset(delta:int):int {
            return reading + delta;
        }

        // EN: Read the stored measurement. RU: Прочитать сохранённое измерение.
        public function get measurement():int {
            return reading;
        }

        // EN: Replace the stored measurement. RU: Заменить сохранённое измерение.
        public function set measurement(value:int):void {
            reading = value;
        }
    }
}
