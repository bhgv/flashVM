// Copyright (c) 2026 bhgv
// EN: Keep owner state and a private field in the independently loaded base plan.
// RU: Хранить состояние владельца и закрытое поле в отдельно загруженном плане базы.
package demo
{
    public class CrossWorkerBase
    {
        public static var constructed:int;
        public var total:int;
        public var localLink:CrossWorkerBase;
        public var payload:*; // Data copied with the instance. / Данные, копируемые с экземпляром.
        private var calls:int = 3;

        // EN: Count real constructor calls and publish an initial value.
        // RU: Учесть реальные вызовы конструктора и установить начальное значение.
        public function CrossWorkerBase(value:int)
        {
            ++constructed;
            total = value;
        }

        // EN: Change the two base-plan fields using the bound receiver.
        // RU: Изменить два поля плана базы через связанного получателя.
        public function adjust(delta:int):int
        {
            total += delta;
            return total + ++calls;
        }

        // EN: Expose a protected declaration used by the separately compiled derived movie.
        // RU: Объявить защищённый метод для отдельно собранного фильма потомка.
        protected function measure():int
        {
            return total;
        }
    }
}
