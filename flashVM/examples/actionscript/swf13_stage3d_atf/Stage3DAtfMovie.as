// Copyright (c) 2026 bhgv
// EN: Source-built legacy ATF upload, format validation and indexed draw.
// RU: Загрузка старого ATF, проверка формата и индексный вывод из исходника.
package
{
    import flash.display.MovieClip;
    import flash.display.Stage3D;
    import flash.display3D.Context3D;
    import flash.display3D.Context3DTextureFormat;
    import flash.display3D.Context3DVertexBufferFormat;
    import flash.display3D.VertexBuffer3D;
    import flash.display3D.IndexBuffer3D;
    import flash.display3D.Program3D;
    import flash.display3D.textures.Texture;
    import flash.display3D.textures.CubeTexture;
    import flash.events.Event;
    import flash.utils.ByteArray;
    import flash.utils.Endian;

    public final class Stage3DAtfMovie extends MovieClip
    {
        private var plane:Stage3D; // Stage owner / Плоскость Stage.

        public function Stage3DAtfMovie()
        {
            super();
            stop();
            plane = stage.stage3Ds[0];
            plane.addEventListener(Event.CONTEXT3D_CREATE, ready);
            plane.requestContext3D();
            trace("pending", plane.context3D == null);
        }

        // EN: Independent legacy ATF fixture at absolute offset 2.
        // RU: Независимый старый ATF с абсолютным смещением 2.
        private function atf(cube:Boolean, etc:Boolean = false):ByteArray
        {
            var bytes:ByteArray = new ByteArray();
            bytes.endian = Endian.LITTLE_ENDIAN; // Offsets do not depend on endian / Смещение независимо от endian.
            bytes.writeByte(99);
            bytes.writeByte(98);
            var faces:int = cube ? 6 : 1;
            var header:Array = [65,84,70,0,0,4 + 17 * faces,cube ? 131 : 3,0,0,1];
            for each (var b:uint in header)
            {
                bytes.writeByte(b);
            }
            // EN: Each face stores BC1 green or ETC1 with no DXT range.
            // RU: Каждая грань — зелёный BC1 либо ETC1 без диапазона DXT.
            var block:Array = etc ?
                [0,0,0,0,0,0,0,0,8,0,255,0,0,0,0,0,0] :
                [0,0,8,224,7,0,0,0,0,0,0,0,0,0,0,0,0];
            for (var face:int = 0; face < faces; face++)
            {
                for each (var v:uint in block)
                {
                    bytes.writeByte(v);
                }
            }
            bytes.position = 1;
            return bytes;
        }

        // EN: Original 1x1 opaque PVRTC-only ATF, four padded 4x4 words.
        // RU: Исходный непрозрачный PVRTC ATF 1x1, четыре слова с дополнением.
        private function pvrtc(cube:Boolean):ByteArray
        { // Construct independent host data / Создать независимые данные.
            var bytes:ByteArray = new ByteArray(); // Stable raw bytes / Байты.
            bytes.endian = Endian.LITTLE_ENDIAN; // Position/endian checked / Проверка.
            bytes.writeByte(99); // Prefix outside ATF / Префикс вне ATF.
            bytes.writeByte(98); // Second prefix byte / Второй байт.
            var faces:int = cube ? 6 : 1; // Face count / Число граней.
            var header:Array = [65,84,70,0,0,4 + 41 * faces,cube ? 131 : 3,0,0,1]; // Legacy header / Заголовок.
            for each (var b:uint in header) // Write exact header / Записать заголовок.
            { // Byte loop / Цикл.
                bytes.writeByte(b); // No native alignment / Без выравнивания.
            } // Header complete / Заголовок готов.
            for (var face:int = 0; face < faces; face++) // Face-major / По граням.
            { // Write single mip / Записать mip.
                var lengths:Array = [0,0,0,0,0,32]; // No DXT; PVRTC 32 bytes / Без DXT.
                for each (var lengthByte:uint in lengths) // Length fields / Длины.
                { // Write bytes / Запись.
                    bytes.writeByte(lengthByte); // BE lengths / Длины BE.
                } // Lengths complete / Готово.
                for (var word:int = 0; word < 4; word++) // Minimum word grid / Минимальная сетка.
                { // All words blue / Все слова синие.
                    var raw:Array = [0,0,0,0,30,128,31,128]; // Modulation zero, blue endpoints / Синий.
                    for each (var v:uint in raw) // Exact original word / Слово.
                    { // Write one byte / Байт.
                        bytes.writeByte(v); // Raw LE word / Слово LE.
                    } // Complete word / Слово готово.
                } // Complete PVRTC / PVRTC готов.
                bytes.writeByte(0); // No ETC / Нет ETC.
                bytes.writeByte(0); // Length middle / Средний байт.
                bytes.writeByte(0); // Length low / Младший байт.
            } // Complete faces / Грани готовы.
            bytes.position = 1; // Independent current position / Независимая позиция.
            return bytes; // Borrowed by uploads / Заимствуется.
        } // End fixture / Конец фикстуры.

        // EN: Valid v2 raw 1x1 ATF at offset 2, rejected by SWF13 admission.
        // RU: Корректный raw ATF v2 1x1 со смещением 2, отклоняется SWF13.
        private function versioned():ByteArray
        { // Native format, later guest version / Поздний гостевой формат.
            var bytes:ByteArray = new ByteArray(); // Independent fixture / Фикстура.
            bytes.endian = Endian.LITTLE_ENDIAN; // Not wire endianness / Не порядок ATF.
            var wire:Array = [99,98,65,84,70,0,0,0,255,2,0,0,0,24,3,0,0,1,
                0,0,0,8,0,248,0,0,0,0,0,0,0,0,0,0,0,0,0,0]; // Red BC1, two empty ranges / Красный BC1.
            for each (var b:uint in wire) // Literal bytes / Байты.
            { // Exact write / Точная запись.
                bytes.writeByte(b); // No endian conversion / Без конверсии.
            } // Complete / Готово.
            bytes.position = 1; // Preserve caller cursor / Сохранить позицию.
            return bytes; // Owner remains AS3 / Владелец AS3.
        } // End / Конец.

        // EN: Write one explicit direct AGAL instruction (LE fields).
        // RU: Записать одну явную прямую инструкцию AGAL (LE).
        private function mov(bytes:ByteArray, destination:int, mask:int, source:int):void
        {
            bytes.writeUnsignedInt(0); // MOV / MOV.
            bytes.writeShort(0); // Destination index / Индекс назначения.
            bytes.writeByte(mask);
            bytes.writeByte(destination);
            bytes.writeShort(source);
            bytes.writeByte(0); // No displacement / Без смещения.
            bytes.writeByte(228); // xyzw / xyzw.
            bytes.writeUnsignedInt(0); // va register bank and reserved bits / Банк va.
            bytes.writeUnsignedInt(0);
            bytes.writeUnsignedInt(0);
        }

        // EN: Vertex MOV op,va0 and MOV v0.xy,va1; fragment TEX oc,v0,fs0.
        // RU: Vertex MOV op,va0 и MOV v0.xy,va1; fragment TEX oc,v0,fs0.
        private function shader(fragment:Boolean, encoding:int):ByteArray
        {
            var bytes:ByteArray = new ByteArray();
            bytes.endian = Endian.LITTLE_ENDIAN;
            bytes.writeByte(160);
            bytes.writeUnsignedInt(1);
            bytes.writeByte(161);
            bytes.writeByte(fragment ? 1 : 0);
            if (!fragment)
            {
                mov(bytes,3,15,0);
                mov(bytes,4,3,1);
            }
            else
            {
                bytes.writeUnsignedInt(40); // TEX / TEX.
                bytes.writeShort(0);
                bytes.writeByte(15);
                bytes.writeByte(3);
                bytes.writeShort(0); // v0 / v0.
                bytes.writeByte(0);
                bytes.writeByte(228);
                bytes.writeUnsignedInt(4); // Varying bank / Банк varying.
                bytes.writeUnsignedInt(0); // fs0, zero bias / fs0 без bias.
                bytes.writeByte(5); // Sampler bank / Банк fs.
                bytes.writeByte(encoding); // RGBA=0, DXT1=1 / Кодировка.
                bytes.writeByte(0); // clamp, no special flags / Без флагов.
                bytes.writeByte(0); // nearest, no mip / nearest без mip.
            }
            return bytes;
        }

        // EN: Exercise both texture classes, errors and actual indexed coverage.
        // RU: Проверить оба класса текстур, ошибки и индексное покрытие.
        private function ready(event:Event):void
        {
            var ctx:Context3D = plane.context3D;
            ctx.configureBackBuffer(2,2,0,false);
            var texture:Texture = ctx.createTexture(1,1,Context3DTextureFormat.COMPRESSED,false);
            var cube:CubeTexture = ctx.createCubeTexture(1,Context3DTextureFormat.COMPRESSED,false);
            var bytes:ByteArray = atf(false);
            var cubebytes:ByteArray = atf(true);
            texture.uploadCompressedTextureFromByteArray(bytes,2);
            cube.uploadCompressedTextureFromByteArray(cubebytes,2,false);
            var rejects:int = 0;
            try
            {
                texture.uploadCompressedTextureFromByteArray(bytes,2,true);
            }
            catch (error:ArgumentError)
            {
                rejects++;
            }
            try
            {
                texture.uploadCompressedTextureFromByteArray(bytes,0);
            }
            catch (error:ArgumentError)
            {
                rejects++;
            }
            try
            {
                texture.uploadCompressedTextureFromByteArray(cubebytes,2);
            }
            catch (error:ArgumentError)
            {
                rejects++;
            }
            try
            {
                texture.uploadFromByteArray(bytes,2);
            }
            catch (error:ArgumentError)
            {
                rejects++;
            }
            try
            {
                ctx.setRenderToTexture(texture);
            }
            catch (error:ArgumentError)
            {
                rejects++;
            }

            var later:ByteArray = versioned(); // Valid native later format / Поздний нативный формат.
            try // Baseline must refuse / База обязана отказать.
            { // No change on rejection / Без изменения.
                texture.uploadCompressedTextureFromByteArray(later,2); // FP11.0 / FP11.0.
            } // End attempt / Конец.
            catch (lateError:ArgumentError) // Unsupported guest format / Неподдержанный формат.
            { // Record gate / Учёт допуска.
                rejects++; // One additional expected refusal / Ещё один отказ.
            } // End gate check / Конец проверки.

            var vb:VertexBuffer3D = ctx.createVertexBuffer(4,6);
            var positions:Vector.<Number> = new Vector.<Number>();
            positions.push(-1,1,0.5,1,0,0, 1,1,0.5,1,1,0, 1,-1,0.5,1,1,1, -1,-1,0.5,1,0,1);
            vb.uploadFromVector(positions,0,4);
            ctx.setVertexBufferAt(0,vb,0,Context3DVertexBufferFormat.FLOAT_4);
            ctx.setVertexBufferAt(1,vb,4,Context3DVertexBufferFormat.FLOAT_2);
            var ib:IndexBuffer3D = ctx.createIndexBuffer(6);
            var indices:Vector.<uint> = new Vector.<uint>();
            indices.push(0,1,2,0,2,3);
            ib.uploadFromVector(indices,0,6);
            var program:Program3D = ctx.createProgram();
            program.upload(shader(false,0),shader(true,0));
            ctx.setProgram(program);
            ctx.setTextureAt(0,texture);
            ctx.clear(0,0,1,1);
            try
            {
                ctx.drawTriangles(ib);
            }
            catch (error:ArgumentError)
            {
                rejects++;
            }
            program.upload(shader(false,0),shader(true,1));
            ctx.drawTriangles(ib);
            ctx.present();
            // EN: Reuse the same DXT1 logical token and AGAL sampler for ETC1.
            // RU: Повторно использовать логический DXT1-токен и AGAL с ETC1.
            var etcbytes:ByteArray = atf(false,true);
            texture.uploadCompressedTextureFromByteArray(etcbytes,2);
            ctx.drawTriangles(ib);
            ctx.present();
            trace("atf",rejects,bytes.position,cubebytes.position,bytes.endian == Endian.LITTLE_ENDIAN);
            trace("etc",etcbytes.position,etcbytes.endian == Endian.LITTLE_ENDIAN);
            var pvbytes:ByteArray = pvrtc(false); // New representation / Новое представление.
            var pvcube:ByteArray = pvrtc(true); // Complete cube / Полный куб.
            texture.uploadCompressedTextureFromByteArray(pvbytes,2); // Same logical DXT1 / Тот же DXT1.
            cube.uploadCompressedTextureFromByteArray(pvcube,2); // Cube likewise / Аналогично куб.
            ctx.drawTriangles(ib); // Reuse bound sampler / Тот же сэмплер.
            ctx.present(); // Third frame, blue / Третий кадр, синий.
            trace("pvrtc",pvbytes.position,pvcube.position,pvbytes.endian == Endian.LITTLE_ENDIAN); // Verify source cursors / Проверка.
            cube.dispose();
            texture.dispose();
        }
    }
}
