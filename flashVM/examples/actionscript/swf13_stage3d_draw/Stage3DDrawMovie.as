// Copyright (c) 2026 bhgv
// EN: Source-built indexed AGAL color draw and transactional failure.
// RU: Индексированное рисование AGAL из исходников и транзакционный отказ.
package
{
    import flash.display.MovieClip;
    import flash.display.BitmapData; // CPU texture source / Источник текстуры.
    import flash.display3D.textures.CubeTexture; // Face target / Цель-куб.
    import flash.display3D.textures.Texture; // Managed texture / Управляемая текстура.
    import flash.display3D.Context3DTextureFormat; // RGBA admission / Допуск RGBA.
    import flash.display.Stage3D;
    import flash.display3D.Context3D;
    import flash.display3D.Context3DRenderMode;
    import flash.display3D.Context3DProgramType;
    import flash.display3D.Context3DVertexBufferFormat;
    import flash.display3D.VertexBuffer3D;
    import flash.display3D.IndexBuffer3D;
    import flash.display3D.Program3D;
    import flash.events.Event;
    import flash.net.NetConnection; // Local media source / Локальный источник.
    import flash.net.NetStream; // Real managed stream / Управляемый поток.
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
        private var second:Stage3D; // Higher layer / Верхний слой.
        private var lossTarget:Texture; // Retained lost render target / Потерянная цель RTT.
        private var oldSecond:Context3D; // Retired wrapper / Старая обёртка.
        private var secondCalls:int = 0; // Second-layer events / События второго слоя.

        public function Stage3DDrawMovie()
        {
            super();
            stop();
            plane = stage.stage3Ds[0];
            if (stage.stage3Ds.length == 3) // Repeated owner loss / Повторная потеря от хоста.
            {
                second = stage.stage3Ds[1]; // Never replace Stage3D / Не заменять Stage3D.
                second.x = 1; // Preserve placement on loss / Сохранить положение.
                plane.addEventListener(Event.CONTEXT3D_CREATE, lossZero); // Lower owner / Нижний владелец.
                second.addEventListener(Event.CONTEXT3D_CREATE, lossOne); // Lost device / Потерянное устройство.
                plane.requestContext3D(); // No further lower requests / Без новых запросов.
                second.requestContext3D(); // Initial upper / Первичный верхний.
                trace("loss pending"); // Owner boundary / Граница владельца.
                return; // Isolated stress fixture / Отдельная нагрузка.
            }
            if (stage.stage3Ds.length == 2) // Dedicated two-plane host fixture / Два тестовых слоя.
            {
                second = stage.stage3Ds[1]; // Independent identity / Отдельная идентичность.
                plane.addEventListener(Event.CONTEXT3D_CREATE, multiZero); // Lower plane / Нижний слой.
                second.addEventListener(Event.CONTEXT3D_CREATE, multiOne); // Upper plane / Верхний слой.
                plane.requestContext3D(); // Round-robin first / Первая очередь.
                plane.requestContext3D(); // Must not starve second / Не блокирует второй.
                second.requestContext3D(); // Another pending plane / Второй ожидающий слой.
                second.requestContext3D(); // Retire this request / Удалить этот запрос.
                var connection:NetConnection = new NetConnection(); // AS3 constructor / Конструктор AS3.
                connection.connect(null); // Local stream, no transport / Локальный поток, без сети.
                var video:* = stage.stageVideos[0]; // Host-configured plane / Слой хоста.
                video.attachNetStream(new NetStream(connection)); // Retained by plane / Удерживается слоем.
                graphics.beginFill(0xffff00); // Yellow 2D HUD / Жёлтый HUD.
                graphics.drawRect(1, 1, 1, 1); // Over both planes / Над обоими слоями.
                graphics.endFill(); // Finish vector path / Завершить вектор.
                trace("planes pending", stage.stage3Ds.length, plane !== second); // Oracle / Эталон.
                return; // Separate multi-plane scenario / Отдельный сценарий.
            }
            plane.addEventListener(Event.CONTEXT3D_CREATE, ready);
            plane.requestContext3D(Context3DRenderMode.SOFTWARE);
            plane.requestContext3D();
            plane.requestContext3D();
            plane.requestContext3D(); // Texture test / Тест текстуры.
            plane.requestContext3D(); // GC boundary / Граница GC.
            plane.requestContext3D(); // Two-pass target / Два прохода.
            plane.requestContext3D(); // Target-only root / Корень цели.
            plane.requestContext3D(); // Survives GC / Переживает GC.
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

        // EN: Encode tex oc,fc0,fs7 <2d,nearest,clamp,mipnone>.
        // RU: Кодировать tex oc,fc0,fs7 с точным полем сэмплера.
        private function textureShader():ByteArray
        {
            var bytes:ByteArray = new ByteArray(); // Temporary wire recipe / Рецепт.
            bytes.endian = Endian.LITTLE_ENDIAN; // AGAL integer order / Порядок.
            bytes.writeByte(0xa0); // Version tag / Маркер.
            bytes.writeUnsignedInt(1); // AGAL1 / Версия.
            bytes.writeByte(0xa1); // Stage tag / Маркер стадии.
            bytes.writeByte(1); // Fragment / Фрагмент.
            bytes.writeUnsignedInt(40); // tex opcode / Код tex.
            bytes.writeShort(0); // oc0 / Назначение.
            bytes.writeByte(15); // Write RGBA / Маска.
            bytes.writeByte(3); // Output bank / Банк.
            bytes.writeShort(0); // fc0 / Координаты.
            bytes.writeByte(0); // Direct offset / Смещение.
            bytes.writeByte(228); // xyzw swizzle / Селекторы.
            bytes.writeByte(1); // Constant bank / Константы.
            bytes.writeByte(0); // Reserved / Резерв.
            bytes.writeShort(0); // Direct index / Прямой индекс.
            bytes.writeShort(7); // fs7 slot / Слот.
            bytes.writeByte(0); // LOD bias / Смещение LOD.
            bytes.writeByte(0); // Reserved / Резерв.
            bytes.writeUnsignedInt(5); // Type 5, remaining flags zero / fs, флаги ноль.
            return bytes; // No retained source / Источник не удерживается.
        }

        // EN: Only Context3D retains the live selected texture and program.
        // RU: Только Context3D удерживает живую текстуру и программу.
        private function setupTexture(ctx:Context3D):void
        {
            setup(ctx); // Same clip triangle / Тот же треугольник.
            var program:Program3D = ctx.createProgram(); // Owner resource / Ресурс.
            program.upload(agal(0), textureShader()); // Validated pair / Пара.
            ctx.setProgram(program); // Strong managed edge / Сильная связь.
            var tex:Texture = ctx.createTexture(1, 1, Context3DTextureFormat.BGRA, false); // One texel / Тексель.
            var image:BitmapData = new BitmapData(1, 1, true, 0xff174567); // Exact color / Цвет.
            tex.uploadFromBitmapData(image); // Snapshot / Копия.
            image.dispose(); // Texture independent of source / Независимое хранение.
            ctx.setTextureAt(7, tex); // Strong fs edge / Сильная связь fs.
            color(ctx, 0, 0); // UV = 0,0 / Координаты.
        }

        // EN: Draw into a live 2D texture, reject invalid selection and
        // feedback, sample it into back, and select cube face 5 as a color target.
        // RU: Рисовать в 2D, отклонить неверный выбор и feedback,
        // выбрать результат в back и грань 5 куба как цветовую цель.
        private function renderTarget(ctx:Context3D):int
        {
            setup(ctx);
            ctx.clear(0, 0, 1, 1);
            var target:Texture = ctx.createTexture(2, 2, Context3DTextureFormat.BGRA, true);
            ctx.setRenderToTexture(target, true);
            var rejects:int = 0;
            try
            {
                ctx.drawTriangles(indices, 0, 1);
            }
            catch (error:Error)
            {
                rejects++;
            }
            ctx.clear(1, 0, 0, 1);
            ctx.setDepthTest(true, Context3DCompareMode.LESS);
            color(ctx, 0, 1);
            ctx.drawTriangles(indices, 0, 1);
            var cropped:BitmapData = new BitmapData(1, 1, true, 0);
            ctx.drawToBitmapData(cropped);
            if (cropped.getPixel32(0, 0) != 0xff00ff00)
            {
                throw new Error("active target snapshot mismatch");
            }
            cropped.dispose();
            try
            {
                ctx.drawToBitmapData(cropped);
            }
            catch (error:ArgumentError)
            {
                rejects++;
            }
            try
            {
                ctx.drawToBitmapData(null);
            }
            catch (error:TypeError)
            {
                rejects++;
            }
            try
            {
                ctx.setRenderToTexture(target, true, 3); // Rejected count / Недопустимое число.
            }
            catch (error:ArgumentError)
            {
                rejects++;
            }
            try
            {
                ctx.setRenderToTexture(target, true, 0, 1);
            }
            catch (error:ArgumentError)
            {
                rejects++;
            }
            var program:Program3D = ctx.createProgram();
            program.upload(agal(0), textureShader());
            ctx.setProgram(program);
            ctx.setTextureAt(7, target);
            color(ctx, 0, 0);
            try
            {
                ctx.drawTriangles(indices, 0, 1);
            }
            catch (error:ArgumentError)
            {
                rejects++;
            }
            ctx.setRenderToBackBuffer();
            var cube:CubeTexture = ctx.createCubeTexture(1, Context3DTextureFormat.BGRA, true);
            ctx.setRenderToTexture(cube, false, 0, 5);
            ctx.clear(1, 0, 0, 1);
            ctx.setRenderToBackBuffer();
            cube.dispose();
            var dead:Texture = ctx.createTexture(1, 1, Context3DTextureFormat.BGRA, true);
            dead.dispose();
            try
            {
                ctx.setRenderToTexture(dead);
            }
            catch (error:ArgumentError)
            {
                rejects++;
            }
            ctx.drawTriangles(indices, 0, 1);
            var larger:BitmapData = new BitmapData(3, 3, false, 0xff123456);
            ctx.drawToBitmapData(larger);
            if (larger.getPixel(0, 0) != 0x00ff00 || larger.getPixel(1, 1) != 0x0000ff ||
                larger.getPixel(2, 2) != 0x123456)
            {
                throw new Error("back snapshot clipping mismatch");
            }
            larger.dispose();
            ctx.present();
            return rejects;
        }


        // EN: Scope is the sole root once this function returns.
        // RU: После возврата область — единственный корень текстуры.
        private function targetOnly(ctx:Context3D):void
        {
            var target:Texture = ctx.createTexture(4, 4, Context3DTextureFormat.BGRA, true);
            ctx.setRenderToTexture(target, true);
            ctx.clear(1, 0, 0, 1, 0.75, 3);
        }


        // EN: Draw after GC, then dispose another selected target.
        // RU: Рисовать после GC, затем удалить другую выбранную цель.
        private function targetAfterGC(ctx:Context3D):void
        {
            ctx.drawTriangles(indices, 0, 1);
            ctx.setRenderToBackBuffer();
            var doomed:Texture = ctx.createTexture(4, 4, Context3DTextureFormat.BGRA, true);
            ctx.setRenderToTexture(doomed);
            doomed.dispose();
            ctx.clear(0, 0, 1, 1);
            ctx.drawTriangles(indices, 0, 1);
            ctx.present();
        }


        private function ready(event:Event):void
        {
            var ctx:Context3D = plane.context3D;
            calls++;
            var rejects:int = 0;
            if (calls == 1)
            {
                plane.x = 1; // Stage pixel placement / Положение в пикселях Stage.
                plane.y = 1;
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
                plane.visible = false; // Front stays readable / Front остаётся доступен.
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
                plane.visible = true;
                plane.x = -1; // Clip / Отсечь.
                plane.y = 0;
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
            }
            else if (calls == 4)
            {
                setupTexture(ctx); // No local texture reference survives / Без локальной ссылки.
                var dead:Texture = ctx.createTexture(1, 1, Context3DTextureFormat.BGRA, false); // Independent / Отдельная.
                dead.dispose(); // Invalid token / Просроченный токен.
                try { ctx.setTextureAt(7, dead); } // Must preserve prior binding / Сохранить привязку.
                catch (error:ArgumentError) { rejects++; }
                try { ctx.setTextureAt(8, null); } // Reject out of bounds / Вне диапазона.
                catch (error:RangeError) { rejects++; }
                ctx.clear(0, 0, 1, 1); // Background / Фон.
                ctx.drawTriangles(indices, 0, 1); // Sample fs7 / Выборка.
                ctx.present(); // Publish pixels / Опубликовать.
                trace("tex", rejects); // Native runner checks color / Проверка цвета.
            }
            else if (calls == 5)
            {
                ctx.clear(0, 0, 1, 1); // GC ran between events / Между событиями GC.
                ctx.drawTriangles(indices, 0, 1); // Texture survives solely through slot / Только слот.
                ctx.setTextureAt(7, null); // Release slot / Снять привязку.
                try { ctx.drawTriangles(indices, 0, 1); } // Reject missing texture / Нет текстуры.
                catch (error:Error) { rejects++; }
                ctx.present(); // Earlier successful pixels must survive / Сохранить результат.
                trace("tex-gc", rejects); // Expected one error / Одна ошибка.
            }
            else if (calls == 6)
            {
                trace("rtt", renderTarget(ctx));
            }
            else if (calls == 7)
            {
                targetOnly(ctx);
                trace("rtt-selected");
            }
            else
            {
                targetAfterGC(ctx);
                trace("rtt-gc");
            }
        }


        // EN: One persistent lower context; a lost upper must never reenter it.
        // RU: Один постоянный нижний контекст; потеря верхнего его не вызывает.
        private function lossZero(event:Event):void
        {
            plane.context3D.configureBackBuffer(2, 2, 0, false); // Own front / Свой front.
            plane.context3D.clear(0, 0, 1, 1); // Blue / Синий.
            plane.context3D.present(); // Publish once / Один показ.
            trace("loss lower"); // Exactly once / Ровно один раз.
        }


        // EN: Retain an active RTT target on every generation, then lose it.
        // RU: Удерживать активную цель RTT каждого поколения, затем терять.
        private function lossOne(event:Event):void
        {
            var ctx:Context3D = second.context3D; // Current generation / Текущее поколение.
            var rejected:int = 0; // Old resources cannot revive / Старые ресурсы не оживают.
            if (oldSecond !== null)
            {
                if (stage.stage3Ds[1] !== second || second.x != 1 || !second.visible || ctx === oldSecond)
                {
                    throw new Error("lost plane identity or placement changed"); // Invalid restoration / Ошибка восстановления.
                }
                try
                {
                    oldSecond.clear(0, 1, 0, 1); // Stale context / Старый контекст.
                }
                catch (oldContext:Error)
                {
                    ++rejected; // Must fail / Должен быть отказ.
                }
                try
                {
                    ctx.setTextureAt(0, lossTarget); // Stale target on the new device / Старая цель на новом устройстве.
                }
                catch (oldTexture:Error)
                {
                    ++rejected; // Must fail / Должен быть отказ.
                }
                if (rejected != 2)
                {
                    throw new Error("lost resources revived"); // Incorrect generation / Ошибка поколения.
                }
            }
            ctx.configureBackBuffer(2, 2, 0, false); // New independent front / Новый front.
            ctx.clear(1, 0, 0, 1); // Red / Красный.
            ctx.present(); // Host must read this front / Хост читает этот front.
            lossTarget = ctx.createTexture(4, 4, Context3DTextureFormat.BGRA, true); // Retained target / Удерживаемая цель.
            ctx.setRenderToTexture(lossTarget, true, 0); // Active D24S8 / Активный D24S8.
            ctx.clear(0, 1, 0, 1, 0.5, 7); // Private green target / Зелёная частная цель.
            oldSecond = ctx; // Retain lost wrapper / Удержать старую обёртку.
            trace("loss upper", rejected); // Oracle / Эталон.
        }


        // EN: Lower layer presents opaque blue, then verifies host shrink/growth.
        // RU: Нижний слой выводит синий, затем проверяет уменьшение/рост.
        private function multiZero(event:Event):void
        {
            calls++; // Render boundary / Граница вывода.
            if (calls == 1) // First lower-layer context / Первый контекст.
            {
                plane.context3D.configureBackBuffer(2, 2, 0, false); // Own surface / Своя поверхность.
                plane.context3D.clear(0, 0, 1, 1); // Blue / Синий.
                plane.context3D.present(); // Publish lower plane / Показать нижний.
                trace("plane zero"); // First event / Первое событие.
                return; // Host tests pixels / Хост проверяет пиксели.
            }
            if (second.context3D != null || stage.stage3Ds[1] === second) // Retired identity / Устарела.
            {
                throw new Error("old Stage3D still live"); // Fail / Ошибка.
            }
            var rejected:int = 0; // Count stale calls / Счётчик устаревших вызовов.
            try // Retired handle / Старая обёртка.
            {
                second.requestContext3D(); // Must reject / Должен быть отказ.
            }
            catch (error:Error)
            {
                rejected++; // Rejected / Отклонён.
            }
            try // Retired context / Старый контекст.
            {
                oldSecond.clear(1, 0, 1, 1); // Must not affect lower layer / Не менять нижний.
            }
            catch (error:Error)
            {
                rejected++; // Rejected / Отклонён.
            }
            second = stage.stage3Ds[1]; // New identity / Новая идентичность.
            second.addEventListener(Event.CONTEXT3D_CREATE, multiOne); // New event / Новое событие.
            second.requestContext3D(); // Recreate / Создать заново.
            trace("planes retired", rejected); // Both stale calls / Оба старых вызова.
        }


        // EN: Upper layer presents translucent red, then a new opaque green surface.
        // RU: Верхний слой выводит полупрозрачный красный, затем новый зелёный.
        private function multiOne(event:Event):void
        {
            secondCalls++; // Distinguish original and recreated / Различить контексты.
            var ctx:Context3D = second.context3D; // Exact owner / Точный владелец.
            second.x = 1; // Partial overlap / Частичное пересечение.
            ctx.configureBackBuffer(2, 2, 0, false); // Independent buffer / Независимый буфер.
            ctx.clear(secondCalls == 1 ? 1 : 0, secondCalls == 1 ? 0 : 1, 0,
                      secondCalls == 1 ? 0.5 : 1); // Straight RGBA / Прямой RGBA.
            ctx.present(); // Front snapshot / Front-снимок.
            oldSecond = ctx; // Retain original for stale-call test / Удержать для теста.
            trace("plane one", secondCalls); // Event order / Порядок событий.
        }
    }
}
