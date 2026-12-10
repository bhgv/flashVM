// Copyright (c) 2026 bhgv
// EN: Exercise an authored MovieClip hierarchy using base-typed values and exact private fields.
// RU: Проверить иерархию MovieClip со значениями базового типа и раздельными закрытыми полями.
package demo
{
    public class InheritedMovie extends TunedGauge
    {
        private var retained:BaseGauge;     // Typed strong reference to a separate instance.


        // EN: Construct the document and two siblings, then dispatch by their runtime type.
        // RU: Создать документ и два экземпляра, затем выполнить вызовы по фактическому типу.
        public function InheritedMovie()
        {
            super(5);
            retained = new TunedGauge(10);
            var second:BaseGauge = new TunedGauge(30);
            retained.level = 8;
            trace("document", baseValue(), sample(1), level, currentBias());
            trace("first", retained.baseValue(), retained.sample(2), retained.level);
            trace("second", second.baseValue(), second.sample(3), second.level);
            trace("typed", retained is TunedGauge, second is InheritedMovie);
            var counter:Counter = initializeCounter(new ScaledCounter(3));
            trace("plain", counter.advance(2), counter.reading, counter is ScaledCounter, counter as BaseGauge);
        }


        // EN: Coerce an ordinary object at both sides of a typed call and use its inherited setter.
        // RU: Проверить тип обычного объекта при входе и возврате, затем вызвать унаследованный сеттер.
        private function initializeCounter(counter:Counter):Counter
        {
            counter.reading = 9;
            return counter;
        }
    }
}
