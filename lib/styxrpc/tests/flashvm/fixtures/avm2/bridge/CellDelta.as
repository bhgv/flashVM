/* Copyright (c) 2026 bhgv
 * EN: Read a shared Limbo record through an ordinary AS3 numeric conversion.
 * RU: Прочитать общую запись Limbo через обычное числовое преобразование AS3.
 */
package bridge {
    import flashvm.Ref;

    public class CellDelta {
        private var record:Ref;

        // EN: Keep the live reference while the conversion is pending.
        // RU: Удержать живую ссылку до преобразования.
        public function CellDelta(value:Ref) {
            record = value;
        }

        // EN: Sum the current fields of the record through its StyxRPC lease.
        // RU: Сложить текущие поля записи через её аренду StyxRPC.
        public function valueOf():Object {
            var sum:Number = 0;
            for each (var field:Number in record.value) {
                sum += field;
            }
            return sum;
        }
    }
}
