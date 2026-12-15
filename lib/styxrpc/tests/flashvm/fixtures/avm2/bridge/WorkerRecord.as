// Copyright (c) 2026 bhgv
// EN: Carry a sealed AS3 instance with typed fields through the worker graph.
// RU: Перенести закрытый экземпляр AS3 с типизированными полями через граф потока.
package bridge
{
    public final class WorkerRecord
    {
        public static var constructorRuns:int; // Counts constructor calls in this heap.
        public var ownerGraph:Array;           // Back edge to the argument graph.
        public var boundUpdate:Function;        // Bound method that points back to this instance.
        private var value:int;                 // The copied datum stays private.


        // EN: Count the initial construction and store its typed value.
        // RU: Учесть исходное создание и сохранить типизированное значение.
        public function WorkerRecord(initial:int)
        {
            ++constructorRuns;
            value = initial;
        }


        // EN: Read the private field restored in this heap.
        // RU: Прочитать закрытое поле, восстановленное в этой куче.
        public function current():int
        {
            return value;
        }


        // EN: Return the entered static field through the local class's bound method.
        // RU: Вернуть записанное статическое поле через связанный метод локального класса.
        public static function constructionCount():int
        {
            return constructorRuns;
        }


        // EN: Add delta to the local copy of the field.
        // RU: Прибавить delta к локальной копии поля.
        public function add(delta:int):void
        {
            value += delta;
        }


        // EN: Update the bound copy, checking its identity against an explicit worker argument.
        // RU: Обновить связанную копию и сверить её идентичность с явным аргументом потока.
        public function addFromWorker(alias:WorkerRecord, delta:int):WorkerRecord
        {
            if (alias !== this || ownerGraph[0].record !== this)
            {
                throw "the bound receiver is separate from the argument graph";
            }
            add(delta);
            return this;
        }
    }
}
