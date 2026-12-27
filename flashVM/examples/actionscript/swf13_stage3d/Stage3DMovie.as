// Copyright (c) 2026 bhgv
// EN: Exercise async CPU Context3D creation, present, disposal and recreation.
// RU: Испытать отложенное создание CPU Context3D, показ, удаление и повторное создание.
package
{
    import flash.display.MovieClip;
    import flash.display.Stage3D;
    import flash.display3D.Context3D;
    import flash.display3D.Context3DRenderMode;
    import flash.events.Event;
    import flash.display3D.VertexBuffer3D;
    import flash.display3D.IndexBuffer3D;
    import flash.utils.ByteArray;
    import flash.utils.Endian;

    public final class Stage3DMovie extends MovieClip
    {
        private var plane:Stage3D; // Stable Stage-owned handle / постоянная плоскость Stage.
        private var previous:Context3D; // Retained old context / Удерживаемый старый контекст.
        private var vertices:VertexBuffer3D; // Retained across disposal / Живёт после dispose.
        private var indices:IndexBuffer3D; // Explicitly disposed later / Удаляется явно.
        private var calls:int = 0; // Owner completion count / Число событий владельца.

        // EN: Request a device; the creation event must not execute synchronously.
        // RU: Запросить устройство; событие создания не должно вызываться синхронно.
        public function Stage3DMovie()
        {
            super();
            stop();
            var planes:Vector.<Stage3D> = stage.stage3Ds;
            plane = planes[0];
            trace("initial", planes.length, planes.fixed, plane === stage.stage3Ds[0],
                  plane.context3D == null, plane.visible, plane.x, plane.y);
            plane.x = 3;
            plane.y = 4;
            plane.visible = false;
            trace("placement", plane.x, plane.y, plane.visible);
            plane.addEventListener(Event.CONTEXT3D_CREATE, created);
            plane.requestContext3D(Context3DRenderMode.SOFTWARE);
            // EN: A second request is delivered at the next owner boundary.
            // RU: Второй запрос доставляется на следующей границе владельца.
            plane.requestContext3D();
            trace("pending", plane.context3D == null);
        }

        // EN: Upload source prefixes and absolute byte ranges. Invalid operations
        // must not change any earlier upload; the C test inspects every byte.
        // RU: Загрузить начало Vector и абсолютные диапазоны байтов. Ошибки
        // не должны менять прежние данные; тест C проверяет каждый байт.
        private function geometry(ctx:Context3D):void
        {
            vertices = ctx.createVertexBuffer(3, 2);
            indices = ctx.createIndexBuffer(4);
            var positions:Vector.<Number> = new Vector.<Number>();
            positions.push(1.5, -2.0, 3.25, 4.0);
            vertices.uploadFromVector(positions, 1, 2);
            positions[0] = 100;
            var raw:ByteArray = new ByteArray();
            raw.endian = Endian.LITTLE_ENDIAN;
            raw.writeByte(99);
            raw.writeFloat(0.5);
            raw.writeFloat(-0.25);
            raw.position = 2;
            vertices.uploadFromByteArray(raw, 1, 0, 1);
            raw[1] = 17;
            var order:Vector.<uint> = new Vector.<uint>();
            order.push(1, 65535, 2);
            indices.uploadFromVector(order, 1, 3);
            var packed:ByteArray = new ByteArray();
            packed.endian = Endian.LITTLE_ENDIAN;
            packed.writeShort(258);
            packed.position = 1;
            indices.uploadFromByteArray(packed, 0, 0, 1);
            // Empty range at the exact end is a no-op.
            vertices.uploadFromVector(positions, 3, 0);
            var rejects:int = 0;
            try { vertices.uploadFromVector(positions, 2, 2); }
            catch (error:RangeError) { rejects++; }
            try { vertices.uploadFromByteArray(raw, 2, 0, 1); }
            catch (error:RangeError) { rejects++; }
            try { vertices.uploadFromByteArray(raw, -1, 0, 1); }
            catch (error:RangeError) { rejects++; }
            try { indices.uploadFromVector(null, 0, 1); }
            catch (error:TypeError) { rejects++; }
            order[2] = 65536;
            try { indices.uploadFromVector(order, 0, 3); }
            catch (error:RangeError) { rejects++; }
            try { ctx.createVertexBuffer(3, 65); }
            catch (error:RangeError) { rejects++; }
            try { ctx.createIndexBuffer(0); }
            catch (error:RangeError) { rejects++; }
            // Short-lived buffer must be released by GC, not only by dispose.
            ctx.createIndexBuffer(9);
            trace("geometry", vertices is VertexBuffer3D, indices is IndexBuffer3D,
                  raw.position, packed.position, rejects);
        }

        // EN: Confirm a retained buffer never aliases a new context's tokens.
        // RU: Проверить, что прежний буфер не обращается к токенам нового контекста.
        private function stale():Boolean
        {
            var v:Vector.<Number> = new Vector.<Number>();
            v.push(42, 42);
            try { vertices.uploadFromVector(v, 0, 1); }
            catch (error:Error) { return true; }
            return false;
        }

        // EN: Each event tests one owner-boundary transition and its context identity.
        // RU: Каждое событие проверяет один переход и идентичность контекста.
        private function created(event:Event):void
        {
            calls++;
            var ctx:Context3D = plane.context3D;
            trace("created", calls, event.target === plane, ctx.driverInfo == "Software (FlashVM CPU RGBA8)");
            if (calls == 1)
            {
                previous = ctx;
                ctx.configureBackBuffer(4, 3, 0, false);
                ctx.clear(2, -1, 0, 1);
                ctx.present();
                var rejected:Boolean = false;
                try
                {
                    ctx.configureBackBuffer(6, 5, 0, true);
                }
                catch (error:Error)
                {
                    rejected = true;
                }
                ctx.clear(0, 1, 0, 1);
                geometry(ctx);
                trace("red", ctx === previous, rejected);
            }
            else if (calls == 2)
            {
                ctx.present();
                plane.requestContext3D();
                indices.dispose();
                indices.dispose();
                trace("green", ctx === previous);
            }
            else if (calls == 3)
            {
                ctx.dispose(true);
                var retired:Boolean = false;
                try
                {
                    previous.present();
                }
                catch (error:Error)
                {
                    retired = true;
                }
                trace("disposed", plane.context3D == null, previous.driverInfo == "Disposed", retired, stale());
            }
            else if (calls == 4)
            {
                ctx.configureBackBuffer(4, 3, 0, false);
                ctx.clear(0, 0, 1, 1);
                ctx.present();
                var fresh:IndexBuffer3D = ctx.createIndexBuffer(4);
                var rejectedOld:Boolean = stale();
                vertices.dispose();
                vertices.dispose();
                fresh.dispose();
                trace("blue", ctx !== previous, previous.driverInfo == "Disposed", rejectedOld);
                plane.requestContext3D(Context3DRenderMode.AUTO);
            }
            else
            {
                ctx.dispose(false);
                trace("stopped", plane.context3D == null);
            }
        }
    }
}
