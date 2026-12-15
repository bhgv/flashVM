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
    }
}
