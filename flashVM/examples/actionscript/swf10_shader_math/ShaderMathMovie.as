// Copyright (c) 2026 bhgv
// EN: Source-built PBJ finite math executes in the common ShaderJob C grid.
// RU: Конечная математика PBJ из исходника исполняется общей сеткой C ShaderJob.
package
{
    import flash.display.MovieClip;
    import flash.display.Shader;
    import flash.display.ShaderJob;
    import flash.utils.ByteArray;
    import flash.utils.Endian;


    public final class ShaderMathMovie extends MovieClip
    {
        public function ShaderMathMovie()
        {
            super();
            var shader:Shader = new Shader(program());
            shader.data.input.value = [0, 4, -1.25, 2];
            var result:Vector.<Number> = new Vector.<Number>();
            var job:ShaderJob = new ShaderJob(shader, result, 2, 1);
            job.start(true);
            trace("math", result.length, result[0], result[1], result[2], result[3],
                result[4], result[5], result[6], result[7]);

            // EN: A later lane's domain error preserves the whole previous target.
            // RU: Ошибка области в последующем канале сохраняет всю прежнюю цель.
            shader.data.input.value = [0, -4, -1.25, 2];
            try
            {
                job.start(true);
                trace("unexpected domain");
            }
            catch (e:Error)
            {
                trace("domain", result.length, result[1], result[7]);
            }
        }


        // EN: Emit an RGBA float4 declaration. / RU: Записать объявление float4 RGBA.
        private function parameter(b:ByteArray, q:int, reg:int, name:String):void
        {
            b.writeByte(0xa1);
            b.writeByte(q);
            b.writeByte(4);
            b.writeShort(reg);
            b.writeByte(15);
            b.writeUTFBytes(name);
            b.writeByte(0);
        }


        // EN: Emit a scalar unary operation on one lane of the two registers.
        // RU: Записать скалярную унарную команду одного канала двух регистров.
        private function unary(b:ByteArray, op:int, lane:int):void
        {
            b.writeByte(op);
            b.writeShort(1);
            b.writeByte(0x80 >> lane);
            b.writeShort(0);
            b.writeByte(lane << 6);
            b.writeByte(0);
        }


        // EN: RGBA result = sin, sqrt, fractional part and base-two exp.
        // RU: Результат RGBA = sin, sqrt, дробная часть и степень двойки.
        private function program():ByteArray
        {
            var b:ByteArray = new ByteArray();
            b.endian = Endian.LITTLE_ENDIAN;
            b.writeByte(0xa5);
            b.writeInt(1);
            parameter(b, 1, 0, "input");
            parameter(b, 2, 1, "output");
            unary(b, 0x0c, 0);
            unary(b, 0x16, 1);
            unary(b, 0x1c, 2);
            unary(b, 0x13, 3);
            return b;
        }
    }
}
