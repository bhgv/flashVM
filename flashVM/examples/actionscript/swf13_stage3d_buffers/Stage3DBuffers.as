// Copyright (c) 2026 bhgv
// EN: Source-built Stage3D buffer tutorial and lifetime regression.
// RU: Туториал буферов Stage3D из исходников и регрессия жизненного цикла.
package
{
    import flash.display.MovieClip;
    import flash.display.Stage3D;
    import flash.display3D.Context3D;
    import flash.display3D.VertexBuffer3D;
    import flash.display3D.IndexBuffer3D;
    import flash.events.Event;
    import flash.utils.ByteArray;
    import flash.utils.Endian;

    // EN: A document with state retained between asynchronous owner callbacks.
    // RU: Документ с состоянием между отложенными callback владельца.
    public final class Stage3DBuffers extends MovieClip
    {
        private var plane:Stage3D; // Stable Stage plane / Постоянная плоскость Stage.
        private var oldContext:Context3D; // Retired identity / Старая идентичность.
        private var vertices:VertexBuffer3D; // Original vertex storage / Старое хранилище вершин.
        private var indices:IndexBuffer3D; // Explicitly disposed indices / Явно удаляемые индексы.
        private var temporary:VertexBuffer3D; // Reference dropped for GC / Ссылка, удаляемая для GC.
        private var fresh:IndexBuffer3D; // Replacement resource / Ресурс нового устройства.
        private var points:Vector.<Number>; // Reusable vertices / Повторно используемые вершины.
        private var order:Vector.<uint>; // Reusable indices / Повторно используемые индексы.
        private var phase:int = 0; // Owner event count / Номер события владельца.


        // EN: Subscribe before requesting; the context must still be null on return.
        // RU: Подписаться перед запросом; при возврате контекст ещё null.
        public function Stage3DBuffers()
        {
            super(); // Initialize MovieClip / Инициализировать MovieClip.
            stop(); // Only owner events advance the test / Переходы только по событиям владельца.
            plane = stage.stage3Ds[0];
            plane.addEventListener(Event.CONTEXT3D_CREATE, ready);
            plane.requestContext3D();
            trace("pending", plane.context3D == null);
        }

        // EN: Each event changes one part of the ownership graph.
        // RU: Каждое событие изменяет одну часть графа владения.
        private function ready(event:Event):void
        {
            phase++;
            var ctx:Context3D = plane.context3D;
            if (phase == 1)
            {
                oldContext = ctx;
                ctx.configureBackBuffer(4, 3, 0, false);
                vertices = ctx.createVertexBuffer(3, 2);
                indices = ctx.createIndexBuffer(3);
                temporary = ctx.createVertexBuffer(1, 4);

                // EN: A triangle's positions and indices; no shaders/draw yet.
                // RU: Координаты и индексы треугольника; пока без шейдеров/отрисовки.
                points = new Vector.<Number>(6);
                points[0] = 0;
                points[1] = -0.5;
                points[2] = 0.75;
                points[3] = 0;
                points[4] = -0.75;
                points[5] = 0;
                order = new Vector.<uint>(3);
                order[0] = 0;
                order[1] = 65537; // Low 16 bits give 1 / Младшие 16 бит дают 1.
                order[2] = 2;
                vertices.uploadFromVector(points, 0, 3);
                indices.uploadFromVector(order, 0, 3);

                // EN: Replace one vertex from an independent byte offset.
                // RU: Заменить одну вершину из независимого смещения в байтах.
                var bytes:ByteArray = new ByteArray();
                bytes.endian = Endian.LITTLE_ENDIAN;
                bytes.writeByte(99);
                bytes.writeFloat(0.25);
                bytes.writeFloat(0.5);
                bytes.position = 2;
                vertices.uploadFromByteArray(bytes, 1, 1, 1);
                var indexBytes:ByteArray = new ByteArray();
                indexBytes.endian = Endian.LITTLE_ENDIAN;
                indexBytes.writeShort(1);
                indices.uploadFromByteArray(indexBytes, 0, 2, 1);

                var wrong:Boolean = false;
                var shortData:Boolean = false;
                var size:Boolean = false;
                try
                {
                    vertices.uploadFromVector(points, 2, 2);
                }
                catch (badRange:RangeError)
                {
                    wrong = true;
                }
                try
                {
                    indices.uploadFromByteArray(indexBytes, 1, 0, 1);
                }
                catch (badBytes:RangeError)
                {
                    shortData = true;
                }
                try
                {
                    ctx.createVertexBuffer(0, 2);
                }
                catch (badSize:RangeError)
                {
                    size = true;
                }
                trace("created", vertices is VertexBuffer3D, indices is IndexBuffer3D,
                      bytes.position, indexBytes.position);
                trace("range", wrong, shortData, size);
                plane.requestContext3D();
            }
            else if (phase == 2)
            {
                indices.dispose(); // Free native token / Освободить токен.
                indices.dispose(); // Idempotence / Повтор без эффекта.
                temporary = null; // Next owner GC can finalize / Следующий GC освободит.
                var rejected:Boolean = false;
                try
                {
                    indices.uploadFromVector(order, 0, 1);
                }
                catch (dead:Error)
                {
                    rejected = true;
                }
                trace("released", ctx === oldContext, rejected);
                plane.requestContext3D();
            }
            else if (phase == 3)
            {
                ctx.dispose(true); // Retire all payload, queue new identity / Удалить данные, запросить новый контекст.
                var retired:Boolean = false;
                try
                {
                    vertices.uploadFromVector(points, 0, 3);
                }
                catch (deadContext:Error)
                {
                    retired = true;
                }
                trace("retired", plane.context3D == null, retired);
            }
            else if (phase == 4)
            {
                fresh = ctx.createIndexBuffer(3); // New token table / Новая таблица токенов.
                var stale:Boolean = false;
                try
                {
                    vertices.uploadFromVector(points, 0, 1);
                }
                catch (old:Error)
                {
                    stale = true;
                }
                vertices.dispose(); // Must not touch new device / Не затрагивает новое устройство.
                fresh.uploadFromVector(order, 0, 3);
                trace("replacement", ctx !== oldContext, stale);
                plane.requestContext3D();
            }
            else
            {
                ctx.dispose(false); // No further creation / Без повторного создания.
                trace("finished", plane.context3D == null);
            }
        }
    }
}
