// Copyright (c) 2026 bhgv
// EN: Source-generated structured PBJ through the shared synchronous ShaderJob.
// RU: Структурный PBJ из исходников через общий синхронный ShaderJob.
package
{
    import flash.display.MovieClip;
    import flash.display.Shader;
    import flash.display.ShaderJob;
    import flash.utils.ByteArray;
    import flash.utils.Endian;


    public final class ShaderFlowMovie extends MovieClip
    {
        // EN: Compare IF and SELECT truth tests; verify failed publication.
        // RU: Сравнить условия IF и SELECT; проверить отказ публикации.
        public function ShaderFlowMovie()
        {
            super();
            var target:Vector.<Number> = new Vector.<Number>();
            var shader:Shader = new Shader(program(false));
            var job:ShaderJob = new ShaderJob(shader, target, 1, 1);
            shader.data.values.value = [0, 7, 9];
            job.start(true);
            trace("zero", target[0], target[1]);
            shader.data.values.value = [1, 7, 9];
            job.start(true);
            trace("one", target[0], target[1]);
            shader.data.values.value = [2, 7, 9];
            job.start(true);
            trace("two", target[0], target[1]);
            shader.data.values.value = [-1, 7, 9];
            job.start(true);
            trace("minus", target[0], target[1]);

            // EN: Unused wire bytes do not alter the structured program.
            // RU: Неиспользуемые байты не изменяют структурную программу.
            shader = new Shader(program(false, 0x9d));
            job.shader = shader;
            shader.data.values.value = [0, 7, 9];
            job.start(true);
            trace("padded false", target[0], target[1]);
            shader.data.values.value = [1, 7, 9];
            job.start(true);
            trace("padded true", target[0], target[1]);

            shader = new Shader(program(true));
            job.shader = shader;
            shader.data.values.value = [0, 7, 0];
            job.start(true);
            trace("skipped", target[0], target[1]);
            shader.data.values.value = [1, 7, 0];
            try
            {
                job.start(true);
                trace("unexpected division");
            }
            catch (e:Error)
            {
                trace("failed", target.length, target[0], target[1]);
            }
        }


        // EN: Declare public float cells with qualifier, register, count and name.
        // RU: Объявить публичные float-ячейки с квалификатором, регистром, числом и именем.
        private function parameter(b:ByteArray, q:int, reg:int,
                                   count:int, name:String):void
        {
            b.writeByte(0xa1);
            b.writeByte(q);
            b.writeByte(count);
            b.writeShort(reg);
            b.writeByte((15 << (4 - count)) & 15);
            b.writeUTFBytes(name);
            b.writeByte(0);
        }


        // EN: Emit ordinary opcode with bank words, lane mask and source swizzle.
        // RU: Записать обычный код со словами банков, маской и swizzle источника.
        private function operation(b:ByteArray, op:int, dst:int, mode:int,
                                   src:int, swizzle:int, padding:int = 0):void
        {
            b.writeByte(op);
            b.writeShort(dst);
            b.writeByte(mode);
            b.writeShort(src);
            b.writeByte(swizzle);
            b.writeByte(padding);
        }


        // EN: Write scalar source descriptor and its unused trailing byte.
        // RU: Записать описание скалярного источника и неиспользуемый хвост.
        private function operand(b:ByteArray, reg:int, lane:int, padding:int = 0):void
        {
            b.writeShort(reg);
            b.writeByte(lane << 6);
            b.writeByte(padding);
        }


        // EN: IF has a scalar int condition; ELSE/ENDIF have no operands.
        // RU: IF имеет скалярное int-условие; ELSE/ENDIF не имеют операндов.
        private function branch(b:ByteArray, op:int, condition:int, padding:int):void
        {
            b.writeByte(op);
            b.writeByte(padding);
            b.writeByte(padding);
            b.writeByte(padding);
            if (op == 0x34)
            {
                operand(b, condition, 0, padding);
            }
            else
            {
                for (var i:int = 0; i < 4; i++)
                {
                    b.writeByte(padding);
                }
            }
        }


        // EN: Choose via IF into output.r and SELECT into output.g.
        // RU: Выбор IF в output.r, SELECT в output.g.
        private function program(divide:Boolean, padding:int = 0):ByteArray
        {
            var b:ByteArray = new ByteArray();
            b.endian = Endian.LITTLE_ENDIAN;
            b.writeByte(0xa5);
            b.writeInt(1);
            parameter(b, 1, 0, 3, "values");
            parameter(b, 2, 1, 2, "output");
            operation(b, 0x1e, 0x8000, 0x80, 0, 0);
            branch(b, 0x34, 0x8000, padding);
            operation(b, 0x1d, 1, 0x80, 0, 0x40, padding);
            if (divide)
            {
                operation(b, 0x05, 1, 0x80, 0, 0x80);
            }
            branch(b, 0x35, 0, padding);
            operation(b, 0x1d, 1, 0x80, 0, 0x80, padding);
            branch(b, 0x36, 0, padding);
            b.writeByte(0x33);
            b.writeShort(1);
            b.writeByte(0x40);
            operand(b, 0x8000, 0, padding);
            operand(b, 0, 1, padding);
            operand(b, 0, 2, padding);
            return b;
        }
    }
}
