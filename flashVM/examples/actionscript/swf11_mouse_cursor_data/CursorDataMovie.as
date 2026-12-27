// Copyright (c) 2026 bhgv
// EN: Register two original pixel frames, then modify the script-owned sources.
// RU: Зарегистрировать два собственных кадра, затем изменить исходные объекты AS3.
package
{
    import flash.display.MovieClip;
    import flash.display.BitmapData;
    import flash.geom.Point;
    import flash.ui.Mouse;
    import flash.ui.MouseCursorData;
    import flash.utils.getQualifiedClassName;

    public final class CursorDataMovie extends MovieClip
    {
        public function CursorDataMovie()
        {
            super();
            stop();
            var data:MouseCursorData = new MouseCursorData();
            trace("class", getQualifiedClassName(data));
            trace("defaults", data.data === null, data.frameRate, data.hotSpot.x, data.hotSpot.y);
            var first:BitmapData = new BitmapData(2, 2, true, 0x11223344);
            var second:BitmapData = new BitmapData(2, 2, true, 0xaa445566);
            var frames:Vector.<BitmapData> = new Vector.<BitmapData>(2);
            frames[0] = first;
            frames[1] = second;
            data.data = frames;
            data.hotSpot = new Point(1, 0);
            data.frameRate = 12.5;

            // EN: Exact field types; a failed write preserves the prior reference.
            // RU: Точные типы полей; ошибочная запись сохраняет прежнюю ссылку.
            var dynamicData:Object = data;
            try
            {
                dynamicData.data = new Vector.<Object>(1);
            }
            catch (e:TypeError)
            {
                trace("type", e.errorID);
            }
            trace("preserved", data.data === frames);
            Mouse.registerCursor("demo", data);
            Mouse.cursor = "demo";
            trace("selected", Mouse.cursor);

            // EN: A malformed replacement must not remove the old registration.
            // RU: Ошибочная замена не должна уничтожать прежнюю регистрацию.
            data.hotSpot.x = 2;
            try
            {
                Mouse.registerCursor("demo", data);
            }
            catch (e:ArgumentError)
            {
                trace("hotspot", e.errorID, Mouse.cursor);
            }
            data.hotSpot.x = 1;
            Mouse.unregisterCursor("demo");
            trace("removed", Mouse.cursor);
            try
            {
                Mouse.cursor = "demo";
            }
            catch (e:ArgumentError)
            {
                trace("unavailable", e.errorID);
            }
            Mouse.registerCursor("final", data);
            Mouse.cursor = "final";
            first.setPixel32(0, 0, 0xffffffff);
            second.dispose();
            frames[0] = null;
            frames[1] = null;
            trace("after mutation", Mouse.cursor);
        }
    }
}
