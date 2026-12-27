// Copyright (c) 2026 bhgv
// EN: Observe a counted binary TCP send and real output-progress notifications.
// RU: Наблюдать отправку двоичных байтов TCP и реальные уведомления хода записи.
package
{
    import flash.display.MovieClip;             // EN: Document root. RU: Корень документа.
    import flash.events.Event;                  // EN: Connect and close. RU: Соединение и закрытие.
    import flash.events.OutputProgressEvent;    // EN: Native Number counters. RU: Счётчики Number.
    import flash.net.Socket;                     // EN: Binary TCP stream. RU: Двоичный поток TCP.
    import flash.utils.getDefinitionByName;      // EN: Check reflection. RU: Проверить рефлексию.


    // EN: One document owns its socket and two sequential connection attempts.
    // RU: Документ владеет сокетом и двумя последовательными попытками соединения.
    public final class OutputProgressMovie extends MovieClip
    {
        public var connection:Socket;           // EN: Owned socket. RU: Собственный сокет.
        private var attempts:uint = 0;          // EN: Connected attempts. RU: Состоявшиеся попытки.
        private var previous:Number = 0;        // EN: Last total per attempt. RU: Последний total.
        private var valid:Boolean = true;        // EN: Invariants across partial writes. RU: Инварианты.


        // EN: Verify explicit payloads, then arrange real asynchronous transport.
        // RU: Проверить явные события, затем запустить настоящий асинхронный транспорт.
        public function OutputProgressMovie()
        {
            super();                            // EN: Initialize MovieClip. RU: Инициализировать MovieClip.
            stop();                             // EN: Keep one frame. RU: Оставить один кадр.
            var empty:OutputProgressEvent = new OutputProgressEvent(OutputProgressEvent.OUTPUT_PROGRESS);
                                                // EN: Missing counters default to zero. RU: По умолчанию нули.
            trace("default", empty.bytesPending, empty.bytesTotal, empty is Event);
                                                // EN: Verify defaults and base. RU: Проверить нули и базовый класс.
            var payload:OutputProgressEvent = new OutputProgressEvent("outputProgress", false, false, 5.25, 10.5);
                                                // EN: Number retains fractions. RU: Number сохраняет дроби.
            payload.bytesTotal = 4294967296.5;   // EN: No uint truncation. RU: Без усечения к uint.
            payload.bytesPending = 2.5;          // EN: Explicit event is mutable. RU: Явное событие изменяемо.
            var copy:OutputProgressEvent = payload.clone() as OutputProgressEvent;
                                                // EN: Clone preserves subtype and counters. RU: Копия сохраняет тип.
            trace("clone", copy !== payload, copy.bytesPending, copy.bytesTotal,
                getDefinitionByName("flash.events::OutputProgressEvent") === OutputProgressEvent);
                                                // EN: Clone and reflection. RU: Копирование и рефлексия.
            trace("string", copy.toString());   // EN: Include both counters. RU: Оба счётчика в строке.
            connection = new Socket();          // EN: No network work yet. RU: Сеть ещё не используется.
            trace("idle", connection.bytesPending);
                                                // EN: Disconnected: zero bytes. RU: Без соединения ноль.
            connection.addEventListener(Event.CONNECT, connected);
                                                // EN: Worker result is delivered on owner. RU: Результат во владельце.
            connection.addEventListener(OutputProgressEvent.OUTPUT_PROGRESS, progress);
                                                // EN: Observe actual writes. RU: Наблюдать реальные записи.
            connection.connect("127.0.0.1", 32123);
                                                // EN: Fixture substitutes its chosen loopback port. RU: Порт теста.
        }


        // EN: Queue two disjoint binary messages and inspect unflushed data.
        // RU: Поставить два двоичных сообщения в очередь и проверить буфер до flush.
        private function connected(event:Event):void
        {
            ++attempts;                         // EN: New attempt. RU: Новая попытка.
            previous = 0;                       // EN: Total resets on reconnect. RU: Сброс total при reconnect.
            connection.writeUTFBytes("abc");     // EN: Three bytes, no length. RU: Три байта без длины.
            trace("staged", attempts, connection.bytesPending);
                                                // EN: Exactly three staged bytes. RU: Ровно три байта.
            connection.flush();                 // EN: Queue, not a blocking send. RU: Очередь, не блокирующая отправка.
            connection.writeInt(0x12345678);    // EN: Four big-endian bytes. RU: Четыре байта big-endian.
            var pending:Number = connection.bytesPending;
                                                // EN: Include staged plus unsent bytes. RU: Буфер плюс очередь.
            valid = valid && pending >= 4 && pending <= 7;
                                                // EN: The worker may consume the first packet. RU: Поток мог отправить первый пакет.
            connection.flush();                 // EN: Queue the rest. RU: Передать остаток.
        }


        // EN: Validate a consistent progress snapshot; close/reconnect from the callback.
        // RU: Проверить согласованный снимок прогресса; закрыть и повторить соединение.
        private function progress(event:OutputProgressEvent):void
        {
            valid = valid && event.target === connection && event.currentTarget === connection &&
                !event.bubbles && !event.cancelable && event.bytesPending >= 0 &&
                event.bytesPending <= event.bytesTotal && previous <= event.bytesTotal;
                                                // EN: Monotonic totals, bounded pending. RU: Монотонный total, ограниченный pending.
            previous = event.bytesTotal;         // EN: Retain this snapshot only. RU: Хранить только этот снимок.
            if (event.bytesTotal == 7 && event.bytesPending == 0)
            {
                trace("sent", attempts, valid, connection.bytesPending);
                                                // EN: Both packets accepted by TCP. RU: Оба пакета приняты TCP.
                connection.close();             // EN: Retire this attempt without waiting. RU: Завершить без ожидания.
                trace("closed", connection.bytesPending);
                                                // EN: Retired queue not visible. RU: Старая очередь не видна.
                if (attempts == 1)
                {
                    connection.connect("127.0.0.1", 32123);
                                                // EN: Fresh job and counters. RU: Новая задача и счётчики.
                }                               // EN: No third attempt. RU: Без третьей попытки.
            }                                   // EN: Partial snapshots need no action. RU: Частичные снимки без действий.
        }
    }
}
