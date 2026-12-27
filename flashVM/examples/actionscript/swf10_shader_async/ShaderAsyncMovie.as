/* Copyright (c) 2026 bhgv
 * EN: Owner-tick jobs, round-robin slices and typed completion.
 * RU: Задания порциями владельца, циклическая очередь и типизированное завершение.
 */
package
{
    import flash.display.BitmapData;
    import flash.display.MovieClip;
    import flash.display.Shader;
    import flash.display.ShaderJob;
    import flash.events.Event;
    import flash.events.ShaderEvent;
    import flash.utils.ByteArray;
    import flash.utils.Endian;
    import flash.errors.IllegalOperationError;

    public final class ShaderAsyncMovie extends MovieClip
    {
        private var job:ShaderJob;       // EN: Long vector job. RU: Длинное задание Vector.
        private var cancelJob:ShaderJob; // EN: Partial cancellation. RU: Отмена порции.
        private var replacement:Vector.<Number>; // EN: Next target. RU: Следующая цель.
        private var cancelTarget:Vector.<Number>; // EN: Unchanged on cancel. RU: Не меняется при отмене.
        private var age:int;             // EN: Owner frames seen. RU: Кадры владельца.
        private var done:int;            // EN: Vector completions. RU: Завершения Vector.


        // EN: Admit jobs, return before the first sample, detach original target.
        // RU: Допустить задания, вернуть до отсчёта, отделить исходную цель.
        public function ShaderAsyncMovie()
        {
            var shader:Shader = new Shader(program());
            var target:Vector.<Number> = new Vector.<Number>();
            target.push(99);
            cancelTarget = new Vector.<Number>();
            cancelTarget.push(77);
            cancelJob = new ShaderJob(shader, cancelTarget, 130, 1);
            cancelJob.addEventListener(ShaderEvent.COMPLETE, unexpected);
            cancelJob.start(false);
            job = new ShaderJob(shader, target, 130, 1);
            job.addEventListener(ShaderEvent.COMPLETE, vectorDone);
            job.start();
            trace("queued", job.progress, target.length, target[0]);
            try
            {
                job.start(true);
            }
            catch (error:IllegalOperationError)
            {
                trace("busy");
            }

            // EN: Later assignments affect a new admission, not the queued job.
            // RU: Последующие присваивания влияют на новый допуск, но не на очередь.
            replacement = new Vector.<Number>();
            replacement.push(88);
            job.target = replacement;
            job.width = 1;

            var bytes:ByteArray = new ByteArray();
            bytes.endian = Endian.LITTLE_ENDIAN;
            bytes.writeByte(55);
            var byteJob:ShaderJob = new ShaderJob(shader, bytes, 1, 1);
            byteJob.addEventListener(ShaderEvent.COMPLETE, bytesDone);
            byteJob.start(false);
            var bitmap:BitmapData = new BitmapData(1, 1, true, 0);
            var bitmapJob:ShaderJob = new ShaderJob(shader, bitmap);
            bitmapJob.addEventListener(ShaderEvent.COMPLETE, bitmapDone);
            bitmapJob.start(false);
            addEventListener(Event.ENTER_FRAME, onFrame);
        }


        // EN: Cancel after a real slice; target stays private until completion.
        // RU: Отменить после настоящей порции; цель приватна до завершения.
        private function onFrame(event:Event):void
        {
            ++age;
            if (age == 1)
            {
                trace("partial cancel", cancelJob.progress > 0, cancelJob.progress < 1,
                    cancelTarget.length, cancelTarget[0]);
                cancelJob.cancel();
            }
            if (age == 2)
            {
                trace("partial vector", job.progress > 0, job.progress < 1,
                    replacement.length, replacement[0]);
            }
        }


        // EN: Cancellation must never emit a completion.
        // RU: Отмена никогда не должна выдавать завершение.
        private function unexpected(event:ShaderEvent):void
        {
            trace("unexpected cancelled completion");
        }


        // EN: Validate a retained original result and restart in its listener.
        // RU: Проверить удержанный исходный результат и перезапустить из обработчика.
        private function vectorDone(event:ShaderEvent):void
        {
            ++done;
            var vector:Vector.<Number> = event.vector;
            trace("vector", done, event.target === job, event.currentTarget === job,
                event.bitmapData == null, event.byteArray == null, job.progress,
                vector.length, vector[0], vector[vector.length - 1], vector === replacement);
            if (done == 1)
            {
                job.start(false);
                trace("restart", job.progress, replacement[0]);
            }
            else
            {
                trace("cancel stays", cancelJob.progress > 0, cancelTarget.length, cancelTarget[0]);
                removeEventListener(Event.ENTER_FRAME, onFrame);
            }
        }


        // EN: Other typed fields are null; preserve raw byte position.
        // RU: Другие типизированные поля null; сохранить позицию байтов.
        private function bytesDone(event:ShaderEvent):void
        {
            var result:ByteArray = event.byteArray;
            var source:ShaderJob = ShaderJob(event.target);
            trace("bytes", event.currentTarget === source, event.vector == null,
                event.bitmapData == null, source.progress, result.length, result.position);
            result.position = 0;
            trace("byte values", result.readFloat(), result.readFloat(), result.readFloat(), result.readFloat());
        }


        // EN: Bitmap publication precedes the native completion message.
        // RU: Публикация растра предшествует нативному сообщению завершения.
        private function bitmapDone(event:ShaderEvent):void
        {
            var source:ShaderJob = ShaderJob(event.target);
            trace("bitmap", event.currentTarget === source, event.byteArray == null,
                event.vector == null, source.progress, event.bitmapData.getPixel32(0, 0) == uint(0xffff00ff));
        }


        // EN: Emit a constant float4 PBJ in source form, no tracked binary.
        // RU: Сформировать константный PBJ float4 в исходнике, без бинарника в Git.
        private function program():ByteArray
        {
            var bytes:ByteArray = new ByteArray();
            bytes.endian = Endian.LITTLE_ENDIAN;
            bytes.writeByte(0xa5);
            bytes.writeInt(1);
            bytes.writeByte(0xa1);
            bytes.writeByte(2);
            bytes.writeByte(4);
            bytes.writeShort(0);
            bytes.writeByte(15);
            bytes.writeUTFBytes("output");
            bytes.writeByte(0);
            var values:Array = [1, 0, 1, 1];
            for (var i:int = 0; i < values.length; ++i)
            {
                bytes.endian = Endian.LITTLE_ENDIAN;
                bytes.writeByte(0x32);
                bytes.writeShort(0);
                bytes.writeByte(0x80 >> i);
                bytes.endian = Endian.BIG_ENDIAN;
                bytes.writeFloat(values[i]);
            }
            return bytes;
        }
    }
}
