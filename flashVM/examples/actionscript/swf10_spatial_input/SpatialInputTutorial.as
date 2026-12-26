/* Copyright (c) 2026 bhgv
 * EN: Exercise actual pointer targeting, masks, viewports and local MouseEvent coordinates.
 * RU: Проверить реальный выбор цели, маски, viewport и локальные координаты MouseEvent.
 */
package
{
    import flash.display.MovieClip;
    import flash.events.MouseEvent;
    import flash.geom.Point;
    import flash.geom.Rectangle;
    import flash.geom.PerspectiveProjection;

    public class SpatialInputTutorial extends MovieClip
    {
        private var back:MovieClip = new MovieClip();
        private var container:MovieClip = new MovieClip();
        private var panel:MovieClip = new MovieClip();
        private var maskClip:MovieClip;
        private var panelClicks:int = 0;
        private var backClicks:int = 0;

        public function SpatialInputTutorial()
        {
            super();
            addChild(back);
            fill(back, 300, 220);
            addChild(container);
            container.addChild(panel);
            container.x = 140;
            container.y = 140;
            container.z = 250;
            setCamera(container);
            fill(panel, 100, 100);
            panel.addEventListener(MouseEvent.MOUSE_DOWN, panelDown);
            back.addEventListener(MouseEvent.MOUSE_DOWN, backDown);
            trace("objects", hasPanel(getObjectsUnderPoint(new Point(100, 100))),
                hasPanel(getObjectsUnderPoint(new Point(160, 160))));
        }

        // EN: Search the actual native object list by identity.
        // RU: Найти объект по идентичности в нативном списке.
        private function hasPanel(hits:Array):Boolean
        {
            for each (var hit:Object in hits)
            {
                if (hit === panel)
                    return true;
            }
            return false;
        }

        // EN: Change the parent's viewport on first click, then hide the plane.
        // RU: Изменить viewport предка по первому щелчку, затем скрыть плоскость.
        private function panelDown(event:MouseEvent):void
        {
            report("panel", event);
            trace("mouse", Math.round(panel.mouseX), Math.round(panel.mouseY));
            ++panelClicks;
            if (panelClicks == 1)
            {
                container.scrollRect = new Rectangle(0, 0, 30, 30);
                trace("viewport", hasPanel(getObjectsUnderPoint(new Point(100, 100))));
            }
            else if (panelClicks == 2)
            {
                panel.mask = null;
                removeChild(maskClip);
                container.z = -300;
            }
        }

        // EN: Install an independent mask after the viewport miss.
        // RU: Установить независимую маску после промаха viewport.
        private function backDown(event:MouseEvent):void
        {
            report("back", event);
            ++backClicks;
            if (backClicks == 1)
            {
                container.scrollRect = null;
                maskClip = new MovieClip();
                addChild(maskClip);
                maskClip.x = 140;
                maskClip.y = 140;
                maskClip.z = 250;
                setCamera(maskClip);
                fill(maskClip, 20, 20);
                panel.mask = maskClip;
                trace("mask", hasPanel(getObjectsUnderPoint(new Point(85, 85))),
                    hasPanel(getObjectsUnderPoint(new Point(100, 100))));
            }
            else if (backClicks == 2)
            {
                // EN: Restore the host panel and select it through a separate
                // visual area with independent pose, not panel's own paints.
                // RU: Вернуть панель и выбрать её отдельной областью со своей
                // позой, а не собственными контурами панели.
                container.z = 250;
                panel.graphics.clear();
                var area:MovieClip = new MovieClip();
                addChild(area);
                area.x = 140;
                area.y = 140;
                area.z = 250;
                setCamera(area);
                fill(area, 30, 30);
                area.visible = false;
                area.mouseEnabled = false;
                panel.hitArea = area;
                trace("area-painted", hasPanel(getObjectsUnderPoint(new Point(90, 90))));
            }
        }

        // EN: Stage and target-local coordinates come from one pointer event.
        // RU: Координаты сцены и цели получены из одного события указателя.
        private function report(label:String, event:MouseEvent):void
        {
            trace(label, Math.round(event.localX), Math.round(event.localY),
                Math.round(event.stageX), Math.round(event.stageY));
        }

        // EN: Attach an independent 250-pixel camera.
        // RU: Привязать независимую камеру с фокусом 250 пикселей.
        private function setCamera(clip:MovieClip):void
        {
            clip.transform.perspectiveProjection = new PerspectiveProjection();
            var camera:PerspectiveProjection = clip.transform.perspectiveProjection;
            camera.focalLength = 250;
            camera.projectionCenter = new Point(20, 20);
        }

        // EN: Author a closed filled rectangle.
        // RU: Задать замкнутый прямоугольник с заливкой.
        private function fill(clip:MovieClip, w:Number, h:Number):void
        {
            clip.graphics.beginFill(0x224466);
            clip.graphics.drawRect(0, 0, w, h);
            clip.graphics.endFill();
        }
    }
}
