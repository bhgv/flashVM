// Copyright (c) 2026 bhgv
// EN: Source-built PBJ vector reductions/products through ShaderJob.
// RU: Векторные редукции/произведения PBJ из исходников через ShaderJob.
package
{
    import flash.display.MovieClip;
    import flash.display.Shader;
    import flash.display.ShaderJob;
    import flash.utils.ByteArray;
    import flash.utils.Endian;


    public final class ShaderVectorMathMovie extends MovieClip
    {
        public function ShaderVectorMathMovie()
        {
            super();
            var target:Vector.<Number> = new Vector.<Number>();
            var shader:Shader = new Shader(program(0x24, 1, 0));
            shader.data.right.value = [3, 4, 0];
            var job:ShaderJob = new ShaderJob(shader, target, 1, 1);
            job.start(true);
            trace("length", target.length, target[0]);

            shader = new Shader(program(0x23, 3, 0));
            shader.data.right.value = [0, 4, 0];
            job.shader = shader;
            job.start(true);
            trace("normalize", target.length, target[0], target[1], target[2]);

            shader = new Shader(program(0x26, 3, 1));
            shader.data.right.value = [4, 5, 6];
            shader.data.left.value = [1, 2, 3];
            job.shader = shader;
            job.start(true);
            trace("dot", target[0], target[1], target[2]);

            shader = new Shader(program(0x25, 3, 1));
            shader.data.right.value = [4, 6, 3];
            shader.data.left.value = [1, 2, 3];
            job.shader = shader;
            job.start(true);
            trace("distance", target[0], target[1], target[2]);

            shader = new Shader(program(0x27, 3, 2));
            shader.data.right.value = [1, 2, 3];
            job.shader = shader;
            job.start(true);
            trace("cross alias", target[0], target[1], target[2]);

            // EN: Degenerate normalization must leave the preceding result.
            // RU: Вырожденная нормализация должна сохранить предыдущий результат.
            shader = new Shader(program(0x23, 3, 0));
            shader.data.right.value = [0, 0, 0];
            job.shader = shader;
            try
            {
                job.start(true);
                trace("unexpected zero");
            }
            catch (e:Error)
            {
                trace("zero", target.length, target[0], target[1], target[2]);
            }
        }


        // EN: Return packed high-bit register mask. / RU: Вернуть старшую маску регистра.
        private function laneMask(count:int):int
        {
            return (15 << (4 - count)) & 15;
        }


        // EN: Emit typed register declaration. / RU: Записать тип регистра.
        private function parameter(b:ByteArray, q:int, count:int, reg:int, name:String):void
        {
            b.writeByte(0xa1);
            b.writeByte(q);
            b.writeByte(count);
            b.writeShort(reg);
            b.writeByte(laneMask(count));
            b.writeUTFBytes(name);
            b.writeByte(0);
        }


        // EN: Emit an operation with separate source and destination arities.
        // RU: Записать команду с отдельными арностями источника и назначения.
        private function operation(b:ByteArray, op:int, src:int, nc:int, dc:int, swizzle:int):void
        {
            b.writeByte(op);
            b.writeShort(2);
            b.writeByte((laneMask(dc) << 4) | (nc - 1));
            b.writeShort(src);
            b.writeByte(swizzle);
            b.writeByte(0);
        }


        // EN: Unary, binary or self-aliased vector program.
        // RU: Унарная, бинарная или самосовмещённая векторная программа.
        private function program(op:int, dc:int, mode:int):ByteArray
        {
            var b:ByteArray = new ByteArray();
            b.endian = Endian.LITTLE_ENDIAN;
            b.writeByte(0xa5);
            b.writeInt(1);
            parameter(b, 1, 3, 0, "right");
            if (mode == 1)
            {
                parameter(b, 1, dc, 1, "left");
            }
            parameter(b, 2, dc, 2, "output");
            if (mode != 0)
            {
                operation(b, 0x1d, mode == 1 ? 1 : 0, dc, dc, 0x1b);
            }
            operation(b, op, mode == 2 ? 2 : 0, 3, dc, mode == 2 ? 0x84 : 0x1b);
            return b;
        }
    }
}
