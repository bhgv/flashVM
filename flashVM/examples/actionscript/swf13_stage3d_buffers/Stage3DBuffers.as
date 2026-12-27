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

    public final class Stage3DBuffers extends MovieClip
    {
        private var plane:Stage3D;
        private var oldContext:Context3D;
        private var vertices:VertexBuffer3D;
        private var indices:IndexBuffer3D;
        private var temporary:VertexBuffer3D;
        private var fresh:IndexBuffer3D;
        private var points:Vector.<Number>;
        private var order:Vector.<uint>;
        private var phase:int = 0;

        public function Stage3DBuffers()
        {
            super();
            stop();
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
                points[0] = 0; points[1] = -0.5;
                points[2] = 0.75; points[3] = 0;
                points[4] = -0.75; points[5] = 0;
                order = new Vector.<uint>(3);
                order[0] = 0; order[1] = 65537; order[2] = 2;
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
                try { vertices.uploadFromVector(points, 2, 2); }
                catch (badRange:RangeError) { wrong = true; }
                try { indices.uploadFromByteArray(indexBytes, 1, 0, 1); }
                catch (badBytes:RangeError) { shortData = true; }
                try { ctx.createVertexBuffer(0, 2); }
                catch (badSize:RangeError) { size = true; }
                trace("created", vertices is VertexBuffer3D, indices is IndexBuffer3D,
                      bytes.position, indexBytes.position);
                trace("range", wrong, shortData, size);
                plane.requestContext3D();
            }
            else if (phase == 2)
            {
                indices.dispose();
                indices.dispose();
                temporary = null;
                var rejected:Boolean = false;
                try { indices.uploadFromVector(order, 0, 1); }
                catch (dead:Error) { rejected = true; }
                trace("released", ctx === oldContext, rejected);
                plane.requestContext3D();
            }
            else if (phase == 3)
            {
                ctx.dispose(true);
                var retired:Boolean = false;
                try { vertices.uploadFromVector(points, 0, 3); }
                catch (deadContext:Error) { retired = true; }
                trace("retired", plane.context3D == null, retired);
            }
            else if (phase == 4)
            {
                fresh = ctx.createIndexBuffer(3);
                var stale:Boolean = false;
                try { vertices.uploadFromVector(points, 0, 1); }
                catch (old:Error) { stale = true; }
                vertices.dispose();
                fresh.uploadFromVector(order, 0, 3);
                trace("replacement", ctx !== oldContext, stale);
                plane.requestContext3D();
            }
            else
            {
                ctx.dispose(false);
                trace("finished", plane.context3D == null);
            }
        }
    }
}
