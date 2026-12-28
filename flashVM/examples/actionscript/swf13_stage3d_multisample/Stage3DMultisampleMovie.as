// Copyright (c) 2026 bhgv
// EN: Source-built SWF13 coverage, retained samples and rollback.
// RU: Покрытие SWF13 из исходников, сохранение проб и откат.
package
{
    import flash.display.MovieClip;
    import flash.display.BitmapData;
    import flash.display.Stage3D;
    import flash.display3D.Context3D;
    import flash.display3D.Context3DCompareMode;
    import flash.display3D.Context3DProgramType;
    import flash.display3D.Context3DVertexBufferFormat;
    import flash.display3D.Context3DStencilAction;
    import flash.display3D.Context3DTriangleFace;
    import flash.display3D.VertexBuffer3D;
    import flash.display3D.IndexBuffer3D;
    import flash.display3D.Program3D;
    import flash.events.Event;
    import flash.utils.ByteArray;
    import flash.utils.Endian;

    public final class Stage3DMultisampleMovie extends MovieClip
    {
        private var plane:Stage3D; // Stage owner / Владелец Stage.
        private var calls:int = 0; // Event ordinal / Номер события.

        public function Stage3DMultisampleMovie()
        {
            super();
            stop();
            plane = stage.stage3Ds[0];
            plane.addEventListener(Event.CONTEXT3D_CREATE, ready);
            plane.requestContext3D();
            plane.requestContext3D();
            trace("pending", plane.context3D == null);
        }

        // EN: mov op,va0 or mov oc,fc0; generate exact wire fields.
        // RU: mov op,va0 или mov oc,fc0; генерировать поля формата.
        private function agal(id:int):ByteArray
        {
            var bytes:ByteArray = new ByteArray();
            bytes.endian = Endian.LITTLE_ENDIAN;
            bytes.writeByte(0xa0);
            bytes.writeUnsignedInt(1);
            bytes.writeByte(0xa1);
            bytes.writeByte(id);
            bytes.writeUnsignedInt(0);
            bytes.writeShort(0);
            bytes.writeByte(15);
            bytes.writeByte(3);
            bytes.writeShort(0);
            bytes.writeByte(0);
            bytes.writeByte(228);
            bytes.writeByte(id); // va bank 0, fc bank 1 / Банки.
            bytes.writeByte(0);
            bytes.writeByte(0);
            bytes.writeByte(0);
            bytes.writeUnsignedInt(0);
            bytes.writeUnsignedInt(0);
            return bytes;
        }

        // EN: Upload one fragment color.
        // RU: Загрузить один цвет фрагмента.
        private function color(ctx:Context3D, r:Number, g:Number):void
        {
            var c:Vector.<Number> = new Vector.<Number>();
            c.push(r, g, 0, 1);
            ctx.setProgramConstantsFromVector(Context3DProgramType.FRAGMENT, 0, c, 1);
        }

        // EN: Two complementary triangles meet at a diagonal, at different depths.
        // RU: Два дополняющих треугольника сходятся по диагонали, на разной глубине.
        private function ready(event:Event):void
        {
            var ctx:Context3D = plane.context3D;
            calls++;
            var samples:int = calls == 1 ? 2 : 4;
            ctx.configureBackBuffer(2, 2, samples, true);
            var rejects:int = 0;
            try { ctx.configureBackBuffer(3, 3, 1, true); } catch (error:Error) { rejects++; }
            try { ctx.configureBackBuffer(3, 3, 8, true); } catch (error:Error) { rejects++; }

            var vb:VertexBuffer3D = ctx.createVertexBuffer(6, 4);
            var positions:Vector.<Number> = new Vector.<Number>();
            positions.push(-1, 1, 0.25, 1, 1, 1, 0.25, 1, -1, -1, 0.25, 1,
                1, 1, 0.75, 1, 1, -1, 0.75, 1, -1, -1, 0.75, 1);
            vb.uploadFromVector(positions, 0, 6);
            ctx.setVertexBufferAt(0, vb, 0, Context3DVertexBufferFormat.FLOAT_4);
            var program:Program3D = ctx.createProgram();
            program.upload(agal(0), agal(1));
            ctx.setProgram(program);
            var ib:IndexBuffer3D = ctx.createIndexBuffer(9);
            var order:Vector.<uint> = new Vector.<uint>();
            order.push(0, 1, 2, 3, 4, 5, 0, 1, 9);
            ib.uploadFromVector(order, 0, 9);
            ctx.setDepthTest(true, Context3DCompareMode.LESS);
            ctx.setStencilActions(Context3DTriangleFace.FRONT_AND_BACK, Context3DCompareMode.ALWAYS,
                Context3DStencilAction.SET, Context3DStencilAction.KEEP, Context3DStencilAction.KEEP);
            ctx.setStencilReferenceValue(11, 255, 255);
            ctx.clear(0, 0, 1, 1, 1, 7);
            color(ctx, 1, 0);
            ctx.drawTriangles(ib, 0, 1);
            var bitmap:BitmapData = new BitmapData(2, 2, true, 0);
            ctx.drawToBitmapData(bitmap);
            var interim:Boolean = bitmap.getPixel32(1, 0) == 0xff800080;
            color(ctx, 0, 1);
            ctx.setStencilReferenceValue(19, 255, 255);
            try { ctx.drawTriangles(ib, 3, 2); } catch (error:Error) { rejects++; }
            ctx.drawToBitmapData(bitmap);
            var rollback:Boolean = bitmap.getPixel32(1, 0) == 0xff800080 &&
                bitmap.getPixel32(1, 1) == 0xff0000ff;
            ctx.drawTriangles(ib, 3, 1);
            ctx.drawToBitmapData(bitmap);
            var resolved:Boolean = bitmap.getPixel32(1, 0) == 0xff808000 &&
                bitmap.getPixel32(0, 0) == 0xffff0000 &&
                bitmap.getPixel32(1, 1) == 0xff00ff00;
            ctx.present();
            trace("msaa", samples, rejects, interim, rollback, resolved);
            bitmap.dispose();
            vb.dispose();
            ib.dispose();
            program.dispose();
        }
    }
}
