// Copyright (c) 2026 bhgv
// EN: Source for the C90 detached-raster polling tutorial.
// RU: Исходник фильма для туториала C90 с опросом независимого растра.
package
{
    import flash.display.MovieClip;
    import flash.display.Shader;
    import flash.filters.ShaderFilter;
    import flash.utils.ByteArray;
    import flash.utils.Endian;


    public final class RasterShaderPollMovie extends MovieClip
    {
        public function RasterShaderPollMovie()
        {
            super();
            var child:MovieClip = new MovieClip();
            this.addChild(child);
            child.graphics.beginFill(0xff0000);
            child.graphics.drawRect(2, 1, 2, 1);
            child.graphics.endFill();

            // EN: Build a PBJ nearest sampler of the actual isolated layer.
            // RU: Построить PBJ ближайшей выборки настоящего отдельного слоя.
            var b:ByteArray = new ByteArray();
            b.endian = Endian.LITTLE_ENDIAN;
            b.writeByte(0xa5);
            b.writeInt(1);
            b.writeByte(0xa1);
            b.writeByte(1);
            b.writeByte(2);
            b.writeShort(0);
            b.writeByte(12);
            b.writeUTFBytes("_OutCoord");
            b.writeByte(0);
            b.writeByte(0xa1);
            b.writeByte(2);
            b.writeByte(4);
            b.writeShort(1);
            b.writeByte(15);
            b.writeUTFBytes("output");
            b.writeByte(0);
            b.writeByte(0xa3);
            b.writeByte(7);
            b.writeByte(4);
            b.writeUTFBytes("source");
            b.writeByte(0);
            b.writeByte(0x30);
            b.writeShort(1);
            b.writeByte(0xf0);
            b.writeShort(0);
            b.writeByte(0x10);
            b.writeByte(7);
            var filter:ShaderFilter = new ShaderFilter(new Shader(b));
            filter.rightExtension = 1;
            child.filters = [filter];
            trace("raster poll ready");
        }
    }
}
