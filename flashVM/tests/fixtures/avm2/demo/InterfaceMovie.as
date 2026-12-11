/* Copyright (c) 2026 bhgv
 * EN: Run typed interface dispatch and membership from a SWF 9 document class.
 * RU: Проверить типизированные вызовы и принадлежность интерфейсам из класса документа SWF 9.
 */
package demo {
    import flash.display.MovieClip;

    public class InterfaceMovie extends MovieClip {
        private var meter:IMeter; // EN/RU: Interface-typed field / поле типа интерфейса.

        // EN: Trace accessor, override, cast and function-extraction results.
        // RU: Записать результаты аксессоров, переопределения, приведений и сохранённого метода.
        public function InterfaceMovie() {
            meter = new ScaledMeter();
            meter.measurement = 20;
            var input:Object = meter;
            var frozen:Function = meter.offset;
            var cast:IValue = input as IValue;
            var other:Object = this;
            trace("interface", run(cast) + meter.measurement, frozen(4), input is IMeter, input is IValue, input is ICalibration,
                  other is IValue, (other as IValue) == null, (null as IMeter) == null);
        }

        // EN: Check parameter and return types at the call boundary.
        // RU: Проверить типы параметра и результата на границе вызова.
        private function run(value:IValue):int {
            return value.offset(3);
        }
        // EN: Provide the same method shape without declaring IValue.
        // RU: Объявить метод той же формы без реализации IValue.
        public function offset(delta:int):int {
            return delta;
        }
    }
}
