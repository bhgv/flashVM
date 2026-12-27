// Copyright (c) 2026 bhgv
// EN: Source-generated constant PBJ into transparent and opaque BitmapData.
// RU: Константный PBJ из исходников в прозрачный и непрозрачный BitmapData.
package
{
    import flash.display.BitmapData;
    import flash.display.MovieClip;
    import flash.display.Shader;
    import flash.display.ShaderJob;
    import flash.utils.ByteArray;
    import flash.utils.Endian;


    public final class ShaderBitmapMovie extends MovieClip
    {
        public function ShaderBitmapMovie()
        {
            super();
            var target:BitmapData = new BitmapData(2, 1, true, 0xff123456);
            var shader:Shader = new Shader(program(3, 1));
            // EN: Bitmap dimensions take precedence over job fields.
            // RU: Размеры BitmapData имеют приоритет над полями задания.
            var job:ShaderJob = new ShaderJob(shader, target);
            job.width = 99;
            job.height = -1;
            job.start(true);
            trace("rgb", target.getPixel(0, 0).toString(16),
                target.getPixel32(1, 0).toString(16), job.progress);

            job.shader = new Shader(program(4, 0.5));
            target.lock();
            job.start(true);
            trace("rgba", target.getPixel32(0, 0).toString(16),
                target.getPixel32(1, 0).toString(16));
            target.unlock();

            var opaque:BitmapData = new BitmapData(1, 2, false, 0);
            job.target = opaque;
            job.start(true);
            trace("opaque", opaque.getPixel32(0, 1).toString(16));

            // EN: One/two output channels are not valid BitmapData colors.
            // RU: Один/два канала выхода недопустимы для цвета BitmapData.
            job.target = target;
            for (var n:int = 1; n <= 2; ++n)
            {
                job.shader = new Shader(program(n, 1));
                try
                {
                    job.start(true);
                }
                catch (badChannels:ArgumentError)
                {
                    trace("channels", n, badChannels.errorID, target.getPixel32(0, 0).toString(16));
                }
            }

            job.shader = shader;
            job.target = {};
            try
            {
                job.start(true);
            }
            catch (badTarget:ArgumentError)
            {
                trace("target", badTarget.errorID);
            }

            job.target = target;
            target.dispose();
            try
            {
                job.start(true);
            }
            catch (disposed:ArgumentError)
            {
                trace("disposed", disposed.errorID);
            }
        }


        // EN: Build a float1..4 constant output declaration and individual
        // immediate assignments. No binary fixture is tracked in Git.
        // RU: Сформировать объявление константного выхода float1..4
        // и отдельные присваивания. Двоичная фикстура в Git не хранится.
        private function program(channels:int, alpha:Number):ByteArray
        {
            var b:ByteArray = new ByteArray();
            b.endian = Endian.LITTLE_ENDIAN;
            b.writeByte(0xa5);
            b.writeInt(1);
            b.writeByte(0xa1);
            b.writeByte(2);
            b.writeByte(channels);
            b.writeShort(0);
            b.writeByte(15 & (15 << (4 - channels)));
            b.writeUTFBytes("output");
            b.writeByte(0);
            var values:Array = [1, 0, 1, alpha];
            for (var i:int = 0; i < channels; ++i)
            {
                b.endian = Endian.LITTLE_ENDIAN;
                b.writeByte(0x32);
                b.writeShort(0);
                b.writeByte(0x80 >> i);
                b.endian = Endian.BIG_ENDIAN;
                b.writeFloat(values[i]);
            }
            return b;
        }
    }
}
