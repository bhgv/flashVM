/* Copyright (c) 2026 bhgv
 * EN: Historical control-bank checks and zeroed selected PBJ output.
 * RU: Исторические проверки банков управления и нулевой выбранный выход PBJ.
 */
package
{
    import flash.display.BitmapData;
    import flash.display.MovieClip;
    import flash.display.Shader;
    import flash.display.ShaderData;
    import flash.display.ShaderJob;
    import flash.utils.ByteArray;
    import flash.utils.Endian;

    public final class ShaderControlMovie extends MovieClip
    {
        // EN: Compare both IF/SELECT truth rules, output reset and rollback.
        // RU: Сравнить правила IF/SELECT, обнуление выхода и откат.
        public function ShaderControlMovie()
        {
            var shader:Shader = new Shader(program(0));
            var pixels:Vector.<Number> = new Vector.<Number>();
            var job:ShaderJob = new ShaderJob(shader, pixels, 1, 1);
            shader.data.condition.value = [2, 0, 0, 2];
            job.start(true);
            trace("two", pixels[0], pixels[1], pixels[2], pixels[3]);
            shader.data.condition.value = [0, 0, 0, 1];
            job.start(true);
            trace("one alpha", pixels[0], pixels[1], pixels[2], pixels[3]);
            shader.data.condition.value = [0, 1, 1, 0];
            job.start(true);
            trace("other lanes", pixels[0], pixels[1], pixels[2], pixels[3]);

            var bitmap:BitmapData = new BitmapData(1, 1, true, 0xffffffff);
            job.target = bitmap;
            shader.data.condition.value = [2, 0, 0, 2];
            job.start(true);
            trace("bitmap", bitmap.getPixel32(0, 0).toString(16));
            var retained:ShaderData = shader.data;
            for (var mode:int = 1; mode <= 4; ++mode)
            {
                try
                {
                    shader.byteCode = program(mode);
                    trace("unexpected bank", mode);
                }
                catch (error:ArgumentError)
                {
                    trace("bank", mode, error.errorID, shader.data === retained);
                }
            }

            // EN: Only selected output lanes start at zero; an unrelated
            // temporary is still invalid and the target must remain unchanged.
            // RU: Только выбранные выходы изначально нулевые; посторонняя
            // временная ячейка неверна, цель остаётся прежней.
            job.shader = new Shader(program(5));
            try
            {
                job.start(true);
                trace("unexpected temporary");
            }
            catch (temporary:ArgumentError)
            {
                trace("temporary", temporary.errorID, bitmap.getPixel32(0, 0).toString(16));
            }
        }


        // EN: Emit an explicitly typed register with a high four-lane mask.
        // RU: Записать типизированный регистр с маской четырёх старших каналов.
        private function parameter(bytes:ByteArray, qualifier:int, type:int, reg:int, name:String):void
        {
            bytes.writeByte(0xa1);
            bytes.writeByte(qualifier);
            bytes.writeByte(type);
            bytes.writeShort(reg);
            bytes.writeByte(15);
            bytes.writeUTFBytes(name);
            bytes.writeByte(0);
        }


        // EN: Write one scalar immediate and restore little endian.
        // RU: Записать скалярную константу и восстановить little endian.
        private function load(bytes:ByteArray, lane:int, value:Number):void
        {
            bytes.writeByte(0x32);
            bytes.writeShort(0);
            bytes.writeByte(0x80 >> lane);
            bytes.endian = Endian.BIG_ENDIAN;
            bytes.writeFloat(value);
            bytes.endian = Endian.LITTLE_ENDIAN;
        }


        // EN: Four-byte operand with a wide swizzle and independent padding.
        // RU: Четырёхбайтовый операнд с широким swizzle и отдельным заполнением.
        private function operand(bytes:ByteArray, reg:int, swizzle:int):void
        {
            bytes.writeShort(reg);
            bytes.writeByte(swizzle);
            bytes.writeByte(0);
        }


        // EN: Construct IF and SELECT without writing unused output channels.
        // mode 1/2 selects a float condition; 3/4 mixes a choice bank;
        // mode 5 reads an unrelated uninitialized temporary.
        // RU: Построить IF/SELECT без записи всех выходных каналов.
        // mode 1/2 — float-условие; 3/4 — смешанный банк варианта;
        // mode 5 читает постороннюю неинициализированную временную ячейку.
        private function program(mode:int):ByteArray
        {
            var bytes:ByteArray = new ByteArray();
            bytes.endian = Endian.LITTLE_ENDIAN;
            bytes.writeByte(0xa5);
            bytes.writeInt(1);
            parameter(bytes, 2, 4, 0, "output");
            parameter(bytes, 1, 11, 0x8001, "condition");
            load(bytes, 3, 1);
            bytes.writeByte(0x34);
            bytes.writeShort(0);
            bytes.writeByte(0);
            operand(bytes, mode == 1 ? 1 : 0x8001, 0x1b);
            load(bytes, 1, 0.5);
            bytes.writeByte(0x36);
            bytes.writeShort(0);
            bytes.writeByte(0);
            operand(bytes, 0, 0);
            bytes.writeByte(0x33);
            bytes.writeShort(0);
            bytes.writeByte(0x20);
            operand(bytes, mode == 2 ? 1 : 0x8001, 0xd8);
            operand(bytes, mode == 3 ? 0x8000 : 0, 0xc0);
            operand(bytes, mode == 4 ? 0x8000 : 0, 0);
            if (mode == 5)
            {
                bytes.writeByte(0x1d);
                bytes.writeShort(0);
                bytes.writeByte(0x80);
                operand(bytes, 3, 0);
            }
            return bytes;
        }
    }
}
