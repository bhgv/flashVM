// Copyright (c) 2026 bhgv
// EN: Run a bound task with receiver and fields distributed across two SWFs.
// RU: Запустить связанную задачу с получателем и полями в двух SWF.
package demo
{
    public class CrossWorkerDerived extends CrossWorkerBase
    {
        public var localValue:int;

        // EN: Initialize the base and derived tables before either is copied.
        // RU: Инициализировать таблицы базы и потомка до копирования.
        public function CrossWorkerDerived(value:int)
        {
            super(value);
            localValue = 30;
        }

        // EN: Verify aliasing, then mutate fields and return the graph to the owner.
        // RU: Проверить общие ссылки, изменить поля и вернуть граф владельцу.
        public function copyGraph(graph:Array):Array
        {
            trace("worker copy");
            var born:int = CrossWorkerBase.constructed;
            var same:Boolean = graph[0] === graph[2] && graph[1] === this && graph[7] === graph
                && graph[3] === graph[4] && graph[5] === CrossWorkerDerived
                && graph[6] === CrossWorkerBase && this is CrossWorkerBase;
            var changed:int = graph[0].adjust(5);
            var inherited:int = graph[3](9);
            localValue += 12;
            return [graph, same, born, changed, inherited];
        }
    }
}
