// Copyright (c) 2026 bhgv
// EN: Source-built indexed AGAL color draw and transactional failure.
// RU: Индексированное рисование AGAL из исходников и транзакционный отказ.
package
{
    import flash.display.MovieClip;
    import flash.display.BitmapData;
    import flash.display3D.textures.Texture;
    import flash.display3D.textures.CubeTexture;
    import flash.display3D.Context3DTextureFormat;
    import flash.display.Stage3D;
    import flash.display3D.Context3D;
    import flash.display3D.Context3DRenderMode;
    import flash.display3D.Context3DProgramType;
    import flash.display3D.Context3DVertexBufferFormat;
    import flash.display3D.VertexBuffer3D;
    import flash.display3D.IndexBuffer3D;
    import flash.display3D.Program3D;
    import flash.events.Event;
    import flash.geom.Rectangle;
    import flash.display3D.Context3DTriangleFace;
    import flash.display3D.Context3DCompareMode;
    import flash.display3D.Context3DClearMask;
    import flash.display3D.Context3DStencilAction; // S8 actions / Операции S8.
    import flash.display3D.Context3DBlendFactor; // Factor constants / Множители.
    import flash.utils.ByteArray;
    import flash.utils.Endian;

    public final class Stage3DDrawMovie extends MovieClip
    {
        private var plane:Stage3D; // Stage owner / Владелец Stage.
        private var indices:IndexBuffer3D; // Retained across events / Между событиями.
        private var calls:int = 0; // Owner boundaries / Границы владельца.

        public function Stage3DDrawMovie()
        {
            super();
            stop();
            plane = stage.stage3Ds[0];
            plane.addEventListener(Event.CONTEXT3D_CREATE, ready);
            plane.requestContext3D(Context3DRenderMode.SOFTWARE);
            plane.requestContext3D();
            plane.requestContext3D();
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

        // EN: Keep only the strong Context3D roots after returning.
        // RU: После возврата остаются только сильные корни Context3D.
        private function setup(ctx:Context3D, depth:Boolean = false):VertexBuffer3D
        {
            ctx.configureBackBuffer(2, 2, 0, depth);
            var vb:VertexBuffer3D = ctx.createVertexBuffer(3, 4);
            uploadPosition(vb, 0.5);
            ctx.setVertexBufferAt(0, vb, 0, Context3DVertexBufferFormat.FLOAT_4);
            var program:Program3D = ctx.createProgram();
            program.upload(agal(0), agal(1));
            ctx.setProgram(program);
            indices = ctx.createIndexBuffer(6);
            var order:Vector.<uint> = new Vector.<uint>();
            order.push(0, 1, 2, 0, 1, 9); // Second triangle invalid / Второй неверен.
            indices.uploadFromVector(order, 0, 6);
            return vb;
        }

        // EN: Change clip-space depth of every vertex, preserving XY/w.
        // RU: Изменить глубину всех вершин clip, сохраняя XY/w.
        private function uploadPosition(vb:VertexBuffer3D, z:Number):void
        {
            var positions:Vector.<Number> = new Vector.<Number>();
            positions.push(-1, 1, z, 1, 1, 1, z, 1, -1, -1, z, 1);
            vb.uploadFromVector(positions, 0, 3);
        }

        // EN: One copied fragment constant; caller vector not retained.
        // RU: Одна копируемая константа; Vector не удерживается.
        private function color(ctx:Context3D, r:Number, g:Number):void
        {
            var c:Vector.<Number> = new Vector.<Number>();
            c.push(r, g, 0, 1);
            ctx.setProgramConstantsFromVector(Context3DProgramType.FRAGMENT, 0, c, 1);
        }

        // EN: Select a texture shader and keep only Context3D roots.
        // RU: Выбрать текстурный шейдер, оставить только корни Context3D.
        private function setupTexture(ctx:Context3D, cube:Boolean = false):void
        {
            var vertex:ByteArray = agal(0);
            // mov v0.xy/xyz, vc0 / UV или направление.
            vertex.writeUnsignedInt(0);
            vertex.writeShort(0);
            vertex.writeByte(cube ? 7 : 3);
            vertex.writeByte(4);
            vertex.writeShort(0);
            vertex.writeByte(0);
            vertex.writeByte(228);
            vertex.writeByte(1);
            vertex.writeByte(0);
            vertex.writeShort(0);
            vertex.writeUnsignedInt(0);
            vertex.writeUnsignedInt(0);
            var fragment:ByteArray = agal(1);
            fragment.position = 7;
            fragment.writeUnsignedInt(40); // tex / Выборка.
            fragment.position = 18;
            fragment.writeByte(228);
            fragment.writeByte(4); // v0 / Межстадийный UV.
            fragment.position = 23;
            fragment.writeShort(7); // fs7 / Слот.
            fragment.writeShort(0); // No bias / Без bias.
            fragment.writeUnsignedInt(cube ? 0x1005 : 5); // cube/2d, clamp, nearest, nomip.
            var program:Program3D = ctx.createProgram();
            program.upload(vertex, fragment);
            ctx.setProgram(program);
            var uv:Vector.<Number> = new Vector.<Number>();
            uv.push(cube ? 0.5 : 0.25, cube ? 0.5 : 0.25, cube ? -1 : 0, 0);
            ctx.setProgramConstantsFromVector(Context3DProgramType.VERTEX, 0, uv, 1);
            var image:BitmapData = new BitmapData(2, 2, true,
                cube ? 0xffe0551a : 0xff174367);
            if (cube)
            {
                var cubeTexture:CubeTexture = ctx.createCubeTexture(2, Context3DTextureFormat.BGRA, false);
                cubeTexture.uploadFromBitmapData(image, 5);
                ctx.setTextureAt(7, cubeTexture);
            }
            else
            {
                var texture:Texture = ctx.createTexture(2, 2, Context3DTextureFormat.BGRA, false);
                texture.uploadFromBitmapData(image);
                ctx.setTextureAt(7, texture);
                ctx.setTextureAt(6, texture);
                ctx.setTextureAt(6, null);
            }
            image.dispose();
        }

        // EN: Exercise texture surviving collection, unbind and explicit dispose.
        // RU: Проверить текстуру после GC, отвязку и явное удаление.
        private function drawTexture(ctx:Context3D):void
        {
            var rejects:int = 0;
            ctx.configureBackBuffer(2, 2, 0, false);
            ctx.clear(0, 0, 1, 1);
            ctx.setBlendFactors(Context3DBlendFactor.ONE, Context3DBlendFactor.ZERO);
            ctx.setColorMask(true, true, true, true);
            ctx.drawTriangles(indices, 0, 1);
            ctx.setTextureAt(7, null);
            try { ctx.drawTriangles(indices, 0, 1); }
            catch (error:Error) { rejects++; }
            var texture:Texture = ctx.createTexture(2, 2, Context3DTextureFormat.BGRA, false);
            ctx.setTextureAt(7, texture);
            texture.dispose();
            try { ctx.drawTriangles(indices, 0, 1); }
            catch (error:Error) { rejects++; }
            try { ctx.setTextureAt(7, texture); }
            catch (error:ArgumentError) { rejects++; }
            ctx.present();
            trace("texture", rejects);
        }

        private function ready(event:Event):void
        {
            var ctx:Context3D = plane.context3D;
            calls++;
            var rejects:int = 0;
            if (calls == 1)
            {
                setup(ctx);
                ctx.clear(0, 0, 1, 1);
                color(ctx, 1, 0);
                ctx.drawTriangles(indices, 0, 1);
                color(ctx, 0, 1);
                // EN: First triangle would become green, but second fails.
                // RU: Первый стал бы зелёным, но второй отклонён.
                try { ctx.drawTriangles(indices); }
                catch (error:ArgumentError) { rejects++; }
                try { ctx.drawTriangles(indices, -1, 1); }
                catch (error:ArgumentError) { rejects++; }
                try { ctx.drawTriangles(indices, 0, -2); }
                catch (error:ArgumentError) { rejects++; }
                ctx.present();
                trace("red", rejects);
            }
            else if (calls == 2)
            {
                var order:Vector.<uint> = new Vector.<uint>();
                order.push(0, 1, 2, 0, 1, 2);
                indices.uploadFromVector(order, 0, 6);
                ctx.clear(0, 0, 1, 1);
                // EN: All-face culling and empty scissor must leave blue unchanged.
                // RU: Отсечение всех граней и пустой scissor сохраняют синий.
                color(ctx, 1, 0);
                ctx.setCulling(Context3DTriangleFace.FRONT_AND_BACK);
                ctx.drawTriangles(indices, 3);
                ctx.setCulling(Context3DTriangleFace.NONE);
                ctx.setScissorRectangle(new Rectangle(4, 4, 1, 1));
                ctx.drawTriangles(indices, 3);
                ctx.setScissorRectangle(null);
                ctx.setScissorRectangle(new Rectangle(-1, -1, 2, 2));
                ctx.setBlendFactors(Context3DBlendFactor.ONE, Context3DBlendFactor.ONE); // Add RGBA / Сложить RGBA.
                ctx.setColorMask(false, true, true, false); // Preserve R/A / Сохранить R/A.
                try { ctx.setBlendFactors(Context3DBlendFactor.ZERO, "invalid"); } // Reject / Отказ.
                catch (error:ArgumentError) { rejects++; } // Preserve accepted pair / Сохранить пару.
                try { ctx.setCulling("invalid"); }
                catch (error:ArgumentError) { rejects++; }
                try { ctx.setScissorRectangle(new Rectangle(NaN, 0, 1, 1)); }
                catch (error:ArgumentError) { rejects++; }
                color(ctx, 1, 1); // Yellow source / Жёлтый источник.
                // EN: Add yellow to blue, but mask prevents a red write: cyan.
                // RU: Сложить жёлтый и синий, маска запрещает R: cyan.
                ctx.drawTriangles(indices, 3); // Default remaining triangle / Остаток.
                ctx.drawTriangles(indices, 6, 0);
                indices.dispose();
                try { ctx.drawTriangles(indices, 0, 0); }
                catch (error:ArgumentError) { rejects++; }
                ctx.present();
                trace("cyan", rejects, Context3DTriangleFace.FRONT == "front",
                      Context3DTriangleFace.BACK == "back",
                      Context3DBlendFactor.ONE_MINUS_SOURCE_ALPHA == "oneMinusSourceAlpha"); // Exact spelling / Точная строка.
            }
            else if (calls == 3)
            {
                var vb:VertexBuffer3D = setup(ctx, true);
                ctx.clear(0, 0, 1, 1, 1, 17, Context3DClearMask.ALL);
                ctx.setDepthTest(true, Context3DCompareMode.LESS);
                ctx.setStencilReferenceValue(17); // Default masks 255 / Маски по умолчанию.
                ctx.setStencilActions(Context3DTriangleFace.FRONT_AND_BACK, Context3DCompareMode.EQUAL,
                    Context3DStencilAction.INCREMENT_SATURATE, Context3DStencilAction.INVERT,
                    Context3DStencilAction.ZERO); // Pass / depth fail / stencil fail.
                uploadPosition(vb, 0.75);
                color(ctx, 1, 0);
                ctx.drawTriangles(indices, 0, 1);
                ctx.setStencilReferenceValue(274, 511, 511); // Low eight bits give 18 / Младшие 8 бит.
                try { ctx.setStencilActions(Context3DTriangleFace.FRONT_AND_BACK, Context3DCompareMode.ALWAYS, "invalid"); } // Reject / Отказ.
                catch (error:ArgumentError) { rejects++; } // Preserve actions / Сохранить операции.
                uploadPosition(vb, 0.25);
                color(ctx, 0, 1);
                try { ctx.drawTriangles(indices); }
                catch (error:ArgumentError) { rejects++; }
                ctx.drawTriangles(indices, 0, 1);
                uploadPosition(vb, 0.5);
                color(ctx, 1, 0);
                ctx.drawTriangles(indices, 0, 1); // Occluded / Закрыто.
                ctx.clear(0, 0, 0, 0, 0, 91, Context3DClearMask.STENCIL);
                ctx.drawTriangles(indices, 0, 1); // Depth fail inverts 91 to 164 / Инверсия при depth fail.
                ctx.setStencilActions(); // Reset actions using defaults / Сброс по умолчанию.
                ctx.present();
                trace("depth", rejects, Context3DClearMask.DEPTH == 2,
                      Context3DCompareMode.GREATER_EQUAL == "greaterEqual",
                      Context3DStencilAction.DECREMENT_WRAP == "decrementWrap"); // Constant / Константа.
                setupTexture(ctx);
            }
            else if (calls == 4)
            {
                drawTexture(ctx);
                setupTexture(ctx, true);
            }
            else
            {
                ctx.clear(0, 0, 1, 1);
                ctx.drawTriangles(indices, 0, 1);
                ctx.present();
                trace("cube");
            }
        }
    }
}
