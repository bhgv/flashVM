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
    import flash.events.EventDispatcher;
    import flash.display.BitmapData;
    import flash.display3D.Context3DTextureFormat;
    import flash.display3D.textures.TextureBase;
    import flash.display3D.textures.Texture;
    import flash.display3D.textures.CubeTexture;
    import flash.display3D.VertexBuffer3D;
    import flash.display3D.IndexBuffer3D;
    import flash.display3D.Program3D;
    import flash.utils.ByteArray;
    import flash.utils.Endian;

    public final class Stage3DMovie extends MovieClip
    {
        private var plane:Stage3D; // Stable Stage-owned handle / постоянная плоскость Stage.
        private var previous:Context3D; // Retained old context / Удерживаемый старый контекст.
        private var vertices:VertexBuffer3D; // Retained across disposal / Живёт после dispose.
        private var indices:IndexBuffer3D; // Explicitly disposed later / Удаляется явно.
        private var texture:Texture; // Retained across disposal / Живёт после dispose.
        private var cube:CubeTexture; // Explicitly disposed later / Удаляется явно.
        private var shader:Program3D; // Retained native program / Удерживаемая программа.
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

        // EN: Upload exact BitmapData and BGRA bytes; the native test inspects
        // all mip/face bytes, including untouched zero-filled ranges.
        // RU: Загрузить BitmapData и BGRA; тест проверяет все mip/face-байты,
        // включая нетронутые нулевые диапазоны.
        private function textures(ctx:Context3D):void
        {
            texture = ctx.createTexture(2, 2, Context3DTextureFormat.BGRA, false);
            cube = ctx.createCubeTexture(2, Context3DTextureFormat.BGRA, false);
            var base:TextureBase = texture;
            var bitmap:BitmapData = new BitmapData(2, 2, true, 0xff123456);
            bitmap.setPixel32(1, 0, 0xff789abc);
            texture.uploadFromBitmapData(bitmap);
            cube.uploadFromBitmapData(bitmap, 2);
            bitmap.setPixel32(0, 0, 0xffffffff);
            var raw:ByteArray = new ByteArray();
            raw.endian = Endian.BIG_ENDIAN;
            raw.writeByte(99);
            raw.writeByte(3);
            raw.writeByte(2);
            raw.writeByte(1);
            raw.writeByte(4);
            raw.position = 2;
            texture.uploadFromByteArray(raw, 1, 1);
            cube.uploadFromByteArray(raw, 1, 5, 1);
            raw[1] = 77;
            var rejects:int = 0;
            try
            {
                texture.uploadFromBitmapData(bitmap, 1);
            }
            catch (error:RangeError)
            {
                rejects++;
            }
            try
            {
                texture.uploadFromByteArray(raw, 2, 1);
            }
            catch (error:RangeError)
            {
                rejects++;
            }
            try
            {
                cube.uploadFromByteArray(raw, 1, 6, 1);
            }
            catch (error:RangeError)
            {
                rejects++;
            }
            try
            {
                cube.uploadFromBitmapData(bitmap, 0, 2);
            }
            catch (error:RangeError)
            {
                rejects++;
            }
            try
            {
                texture.uploadFromBitmapData(null);
            }
            catch (error:TypeError)
            {
                rejects++;
            }
            bitmap.dispose();
            try
            {
                texture.uploadFromBitmapData(bitmap);
            }
            catch (error:ArgumentError)
            {
                rejects++;
            }
            try
            {
                ctx.createTexture(3, 2, Context3DTextureFormat.BGRA, false);
            }
            catch (error:RangeError)
            {
                rejects++;
            }
            try
            {
                ctx.createCubeTexture(2, Context3DTextureFormat.COMPRESSED, false);
            }
            catch (error:ArgumentError)
            {
                rejects++;
            }
            try
            {
                ctx.createTexture(2, 2, Context3DTextureFormat.BGRA, true);
            }
            catch (error:ArgumentError)
            {
                rejects++;
            }
            // EN: Temporary texture is released by GC. / RU: Временную текстуру удаляет GC.
            ctx.createTexture(1, 1, Context3DTextureFormat.BGRA, false);
            trace("textures", base === texture, texture is TextureBase, cube is CubeTexture,
                  cube is EventDispatcher, raw.position, raw.endian == Endian.BIG_ENDIAN, rejects);
        }

        // EN: Generate AGAL1 MOV c0 to op/oc, without a compiled asset.
        // RU: Сгенерировать AGAL1 MOV c0 в op/oc без готового бинарника.
        private function agal(stageId:int):ByteArray
        {
            var bytes:ByteArray = new ByteArray();
            bytes.endian = Endian.LITTLE_ENDIAN;
            bytes.writeByte(0xa0);
            bytes.writeUnsignedInt(1);
            bytes.writeByte(0xa1);
            bytes.writeByte(stageId);
            bytes.writeUnsignedInt(0); // MOV / Копирование.
            bytes.writeShort(0);
            bytes.writeByte(15); // xyzw mask / Маска.
            bytes.writeByte(3); // Output bank / Выход.
            bytes.writeShort(0);
            bytes.writeByte(0);
            bytes.writeByte(228); // xyzw swizzle / Селекторы.
            bytes.writeByte(1); // Constant bank / Константы.
            bytes.writeByte(0);
            bytes.writeByte(0);
            bytes.writeByte(0);
            bytes.writeUnsignedInt(0);
            bytes.writeUnsignedInt(0); // Unused second source / Второй источник не используется.
            bytes.position = 3;
            bytes.endian = Endian.BIG_ENDIAN;
            return bytes;
        }

        // EN: Upload through a bound method, mutate the input and reject invalid
        // replacement. C validates the retained plan, not just trace.
        // RU: Загрузить через связанный метод, изменить вход и отклонить
        // неверную замену. C проверяет удерживаемый план, не только trace.
        private function programs(ctx:Context3D):Boolean
        {
            shader = ctx.createProgram();
            var vertex:ByteArray = agal(0);
            var fragment:ByteArray = agal(1);
            var bound:Function = shader.upload;
            bound(vertex, fragment);
            vertex[7] = 40; // Unsupported tex / Неподдерживаемая выборка.
            var rejects:int = 0;
            try
            {
                shader.upload(vertex, fragment);
            }
            catch (error:ArgumentError)
            {
                rejects++;
            }
            try
            {
                shader.upload(null, fragment);
            }
            catch (error:TypeError)
            {
                rejects++;
            }
            ctx.createProgram(); // Unreferenced program must be collected / Программа для GC.
            return shader is Program3D && vertex.position == 3 && fragment.position == 3 &&
                vertex.endian == Endian.BIG_ENDIAN && rejects == 2;
        }

        // EN: Old context lease cannot reach any recreated device.
        // RU: Прежняя запись контекста не обращается к новому устройству.
        private function staleProgram():Boolean
        {
            try
            {
                shader.upload(agal(0), agal(1));
            }
            catch (error:Error)
            {
                return true;
            }
            return false;
        }

        // EN: Test an old wrapper against the current owner lease.
        // RU: Проверить прежнюю обёртку относительно текущей записи владения.
        private function staleTexture():Boolean
        {
            var raw:ByteArray = new ByteArray();
            raw.writeUnsignedInt(0xffffffff);
            try
            {
                texture.uploadFromByteArray(raw, 0, 1);
            }
            catch (error:Error)
            {
                return true;
            }
            return false;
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
                textures(ctx);
                trace("red", ctx === previous, rejected, programs(ctx));
            }
            else if (calls == 2)
            {
                ctx.present();
                plane.requestContext3D();
                indices.dispose();
                indices.dispose();
                cube.dispose();
                cube.dispose();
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
                trace("disposed", plane.context3D == null, previous.driverInfo == "Disposed", retired, stale(), staleTexture(), staleProgram());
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
                var freshTexture:Texture = ctx.createTexture(1, 1, Context3DTextureFormat.BGRA, false);
                var rejectedTexture:Boolean = staleTexture();
                texture.dispose();
                texture.dispose();
                freshTexture.dispose();
                var freshProgram:Program3D = ctx.createProgram();
                var rejectedProgram:Boolean = staleProgram();
                shader.dispose();
                shader.dispose();
                freshProgram.dispose();
                trace("blue", ctx !== previous, previous.driverInfo == "Disposed",
                      rejectedOld, rejectedTexture, rejectedProgram);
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
