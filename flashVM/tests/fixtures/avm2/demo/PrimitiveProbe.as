/* Copyright (c) 2026 bhgv
 * EN: Record the order in which the VM asks an object for scalar values.
 * RU: Записывать порядок, в котором VM запрашивает у объекта скаляры.
 */
package demo {
    public class PrimitiveProbe {
        private var journal:Array;
        private var label:String;
        private var amount:Number;

        // EN: Retain a caller-owned journal, label and numeric value.
        // RU: Сохранить журнал вызывающего кода, метку и числовое значение.
        public function PrimitiveProbe(log:Array, name:String, value:Number) {
            journal = log;
            label = name;
            amount = value;
        }

        // EN: Record and return the numeric outcome of a number-first conversion.
        // RU: Записать обращение и вернуть число при числовом преобразовании.
        public function valueOf():Object {
            journal.push(label + "V");
            return amount;
        }

        // EN: Record and return the text outcome of a string-first conversion.
        // RU: Записать обращение и вернуть текст при строковом преобразовании.
        public function toString():String {
            journal.push(label + "S");
            return label;
        }
    }
}
