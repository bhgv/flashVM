// Copyright (c) 2026 bhgv
// EN: Declare the VM's local Channel for external Flex compilation.
// RU: Объявить локальный Channel VM для внешнего компилятора Flex.
package flashvm
{
    public final class Channel
    {
        // EN: Declare a local channel initialized with mode and capacity.
        // RU: Объявить локальный канал с режимом и ёмкостью.
        public function Channel(mode:String, capacity:int)
        {
        }

        // EN: Declare a send of a value or a live lease to this queue.
        // RU: Объявить отправку значения или живой аренды в очередь.
        public function send(value:*):void
        {
        }

        // EN: Declare a receive at the channel head.
        // RU: Объявить чтение первого сообщения канала.
        public function recv():*
        {
            return undefined;
        }
    }
}
