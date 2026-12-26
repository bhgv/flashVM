// Copyright (c) 2026 bhgv
// EN: Read a decoded local audio source, compute its PCM peak and resume extraction.
// RU: Прочитать декодированный локальный звук, вычислить пик PCM и продолжить чтение.
package // EN/RU: Document class is in the public package / Класс документа в открытом пакете.
{
    import flash.display.MovieClip; // EN/RU: SWF document root / Корень SWF.
    import flash.events.Event; // EN/RU: Receive load completion / Получить завершение.
    import flash.media.Sound; // EN/RU: Retained decoded source / Удерживаемый декодированный источник.
    import flash.net.URLRequest; // EN/RU: Request through the embedding host / Запрос через хост.
    import flash.utils.ByteArray; // EN/RU: Own sample bytes and a byte cursor / Владеть байтами и позицией.

    // EN: Keep the Sound alive until its callback runs on the owner thread.
    // RU: Удерживать Sound до выполнения callback в потоке владельца.
    public final class SoundExtractTutorial extends MovieClip
    {
        private var sound:Sound = new Sound(); // EN/RU: Own one extraction cursor / Владеть одной позицией чтения.

        // EN: Start a read-only request; its provider must confirm final location.
        // RU: Начать запрос чтения; поставщик подтверждает конечный адрес.
        public function SoundExtractTutorial()
        {
            super(); // EN/RU: Initialize the document MovieClip / Инициализировать MovieClip документа.
            sound.addEventListener(Event.COMPLETE, ready); // EN/RU: Wait for decoded data / Ждать декодированных данных.
            sound.load(new URLRequest("tone.mp3")); // EN/RU: Ask the host for a local source / Запросить локальный источник.
        } // EN/RU: Loading is asynchronous / Загрузка асинхронна.

        // EN: Read bounded pairs of float32, then resume from the source cursor.
        // RU: Прочитать ограниченное число пар float32, затем продолжить с позиции источника.
        private function ready(event:Event):void
        {
            var samples:ByteArray = new ByteArray(); // EN/RU: Destination defaults to big-endian / Буфер big-endian по умолчанию.
            var pairs:Number = sound.extract(samples, 256, 4416); // EN/RU: Seek in 44.1 kHz frames / Позиция в кадрах 44,1 кГц.
            samples.position = 0; // EN/RU: Rewind only the byte cursor / Перемотать только байтовую позицию.
            var peak:Number = 0; // EN/RU: Peak amplitude within this block / Пик амплитуды блока.
            for (var i:uint = 0; i < pairs; i++) // EN/RU: Iterate complete stereo frames / Перебрать целые стереокадры.
            {
                var left:Number = samples.readFloat(); // EN/RU: Left lane of the current pair / Левый канал пары.
                var right:Number = samples.readFloat(); // EN/RU: Right lane follows immediately / Следующий правый канал.
                peak = Math.max(peak, Math.abs(left), Math.abs(right)); // EN/RU: Use absolute amplitude / Учесть модуль амплитуды.
            } // EN/RU: Byte cursor is at the end of extracted data / Позиция в конце данных.
            trace("block", pairs, samples.length, peak > 0, peak <= 1); // EN/RU: Report count and valid range / Число и диапазон.
            var next:ByteArray = new ByteArray(); // EN/RU: Keep the previous block for analysis / Сохранить предыдущий блок.
            trace("next", sound.extract(next, 16), next.length); // EN/RU: Continue without explicit start / Продолжить без позиции.
            sound.removeEventListener(Event.COMPLETE, ready); // EN/RU: Remove the completed subscription / Удалить подписку.
        } // EN/RU: No playback or device access / Без воспроизведения и доступа к устройству.
    } // EN/RU: Managed source and buffers follow GC / Источник и буферы управляются GC.
} // EN/RU: End of the standalone document class / Конец самостоятельного класса.
