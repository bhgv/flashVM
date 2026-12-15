// Copyright (c) 2026 bhgv
// EN: Return an authored Array first constructed inside a worker.
// RU: Вернуть авторский Array, впервые созданный внутри рабочего потока.
package bridge
{
    public dynamic class LazyWorkerArray extends Array
    {
        public static var constructorRuns:int; // Count constructor calls per owner.
        public static const observedPending:Boolean = StaticCellMovie.pendingDuringRestore();
        private var token:String; // Instance state copied from the worker heap.


        // EN: Tag the worker's instance and count its construction.
        // RU: Пометить экземпляр и учесть вызов конструктора в потоке.
        public function LazyWorkerArray()
        {
            super();
            ++constructorRuns;
            token = "worker-only construction";
        }


        // EN: Inspect the restored declared field. RU: Прочитать восстановленное объявленное поле.
        public function label():String
        {
            return token;
        }
    }
}
