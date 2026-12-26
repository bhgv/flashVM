/* Copyright (c) 2026 bhgv
 * EN: Keep native records and their vector edges alive through a host collection.
 * RU: Удержать нативные записи и их векторы через сборку мусора хоста.
 */
package
{
    import flash.display.GraphicsPath;
    import flash.display.GraphicsTrianglePath;
    import flash.display.GraphicsSolidFill;
    import flash.display.GraphicsEndFill;
    import flash.display.IGraphicsData;
    import flash.display.IGraphicsFill;
    import flash.display.MovieClip;
    import flash.events.Event;

    public class GraphicsDataGCMovie extends MovieClip
    {
        private var records:Vector.<IGraphicsData>;
        private var frames:int = 0;

        public function GraphicsDataGCMovie()
        {
            super();

            // EN: No document field holds the records or their vectors separately.
            // RU: Никакое поле документа отдельно не удерживает записи и их векторы.
            var path:GraphicsPath = new GraphicsPath();
            path.moveTo(3, 5);
            records = new Vector.<IGraphicsData>();
            records.push(path,
                new GraphicsTrianglePath(Vector.<Number>([0, 0, 8, 0, 0, 8])),
                new GraphicsSolidFill(0x123456, 0.75), new GraphicsEndFill());
            addEventListener(Event.EXIT_FRAME, verifyAfterGC);
            trace("created", records.length);
        }

        private function verifyAfterGC(event:Event):void
        {
            // EN: The host runs GC before the second exit-frame.
            // RU: Хост вызывает GC перед вторым exit-frame.
            frames++;
            if (frames != 2)
            {
                return;
            }

            var path:GraphicsPath = records[0] as GraphicsPath;
            var mesh:GraphicsTrianglePath = records[1] as GraphicsTrianglePath;
            var fill:GraphicsSolidFill = records[2] as GraphicsSolidFill;
            path.lineTo(7, 9);
            mesh.vertices[2] = 12;
            trace("path", path.data.join(","));
            trace("mesh", mesh.vertices.join(","));
            trace("fill", fill.color, fill.alpha, records[3] is IGraphicsFill);
            removeEventListener(Event.EXIT_FRAME, verifyAfterGC);
        }
    }
}
