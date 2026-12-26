// Copyright (c) 2026 bhgv
// EN: Demonstrate the managed audio event without generating audio output.
// RU: Показать управляемое аудиособытие без вывода звука.
package
{
    import flash.display.MovieClip;       // EN/RU: Root display object / Корневой объект отображения.
    import flash.events.EventDispatcher;  // EN/RU: Event delivery / Доставка событий.
    import flash.events.SampleDataEvent;  // EN/RU: Typed audio payload / Типизированные аудиоданные.
    import flash.utils.ByteArray;         // EN/RU: Managed byte buffer / Управляемый буфер байтов.


    // EN: ASC places the document on the SWF timeline.
    // RU: ASC помещает документ на временную шкалу SWF.
    public final class SampleDataEventTutorial extends MovieClip
    {
        // EN: Build one payload, deliver it and compare the cloned view.
        // RU: Создать одни данные, доставить их и сравнить клонированное представление.
        public function SampleDataEventTutorial()
        {
            super(); // EN/RU: Initialize the base display object / Инициализировать базовый объект.
            stop();  // EN/RU: Prevent timeline repetition / Исключить повторение шкалы.

            // [GC:] EN/RU: One retained buffer / Один удерживаемый буфер.
            var bytes:ByteArray = new ByteArray();
            bytes.writeFloat(0.25); // EN/RU: A single synthetic sample / Один синтетический отсчёт.
            bytes.position = 0;     // EN/RU: Read from the beginning / Читать с начала.

            // EN: Position describes an audio stream; it is not the ByteArray cursor.
            // RU: Позиция описывает аудиопоток, а не курсор ByteArray.
            var message:SampleDataEvent = new SampleDataEvent(SampleDataEvent.SAMPLE_DATA,
                false, false, 128, bytes);
            // EN/RU: Clone retains the same buffer / Клон удерживает тот же буфер.
            var copy:SampleDataEvent = message.clone() as SampleDataEvent;
            trace("alias", copy !== message, copy.data === bytes); // EN/RU: Check identity / Проверить идентичность.

            var receiver:EventDispatcher = new EventDispatcher(); // EN/RU: Independent recipient / Независимый получатель.
            receiver.addEventListener(SampleDataEvent.SAMPLE_DATA, receive); // EN/RU: Subscribe / Подписаться.
            receiver.dispatchEvent(message); // EN/RU: Synchronous delivery / Синхронная доставка.
            receiver.removeEventListener(SampleDataEvent.SAMPLE_DATA, receive); // EN/RU: Release subscription / Снять подписку.
            trace("cursor", copy.position, copy.data.position); // EN/RU: Separate positions / Раздельные позиции.
        }


        // EN: Read one float from the event's buffer; no audio backend is called.
        // RU: Прочитать один float из буфера события; аудиобэкенд не вызывается.
        private function receive(message:SampleDataEvent):void
        {
            trace("sample", message.position, message.data.readFloat()); // EN/RU: Read the payload / Прочитать данные.
        }
    }
}
