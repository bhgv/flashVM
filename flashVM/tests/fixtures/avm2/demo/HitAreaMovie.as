// Copyright (c) 2026 bhgv
// EN: Exercise pointer targeting through a translated invisible hit area.
// RU: Проверить ввод через смещённую невидимую область попадания.
package demo
{
    import flash.display.MovieClip;
    import flash.display.Shape;
    import flash.display.Sprite;
    import flash.events.MouseEvent;

    public class HitAreaMovie extends MovieClip
    {
        private var button:Sprite; // Click recipient with its own separate drawing.
        private var area:Sprite;   // Hidden geometry used for pointer selection.

        // EN: Set up independent paint and input geometry in the same display list.
        // RU: Разместить независимую геометрию рисования и ввода в одном списке сцены.
        public function HitAreaMovie()
        {
            button = new Sprite();
            button.graphics.beginFill(0xff0000);
            button.graphics.drawRect(0, 0, 10, 10);
            button.graphics.endFill();
            button.x = 10;
            button.y = 10;
            addChild(button);
            area = new Sprite();
            var paint:Shape = new Shape();
            paint.graphics.beginFill(0x0000ff);
            paint.graphics.drawRect(5, 0, 12, 10);
            paint.graphics.endFill();
            area.addChild(paint);
            area.x = 40;
            area.y = 10;
            area.visible = false;
            area.mouseEnabled = false;
            addChild(area);
            trace("hit-area|" + (button.hitArea === null));
            button.hitArea = area;
            trace("hit-area|" + (button.hitArea === area));
            stage.addEventListener(MouseEvent.MOUSE_DOWN, press);
        }

        // EN: Record target-local coordinates, move the hit area, then clear it.
        // RU: Записать локальные координаты цели, сдвинуть область, затем сбросить её.
        private function press(event:MouseEvent):void
        {
            if (event.target !== button)
            {
                trace("stage|" + (event.target === stage));
                return;
            }
            trace("button|" + event.localX);
            if (event.stageX == 48)
            {
                area.x += 25;
            }
            else if (event.stageX == 73)
            {
                button.hitArea = null;
            }
        }
    }
}
