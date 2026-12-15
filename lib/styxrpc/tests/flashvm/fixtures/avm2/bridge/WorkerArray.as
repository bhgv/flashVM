// Copyright (c) 2026 bhgv
// EN: Store fields and element aliases on an authored Array passed to a worker.
// RU: Хранить поля и ссылки в авторском Array, передаваемом рабочему потоку.
package bridge
{
    public dynamic class WorkerArray extends Array
    {
        private var title:String = "initial";
        public var ownerGraph:Array;


        public function WorkerArray()
        {
            super("value");
        }


        public function get label():String
        {
            return title;
        }


        public function set label(value:String):void
        {
            title = value;
        }


        // EN: Extend the bound array copy only when its explicit alias and self-edge agree.
        // RU: Расширить связанную копию массива, сверив явную ссылку и цикл.
        public function pushFromWorker(alias:WorkerArray, value:int):WorkerArray
        {
            if (alias !== this || this[1] !== this)
            {
                throw "the bound Array receiver lost its alias";
            }
            push(value);
            return this;
        }
    }
}
