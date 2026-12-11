// Copyright (c) 2026 bhgv
// EN: Draw a Flash 9 scene and verify the AS3 display list before host pixel checks.
// RU: Нарисовать сцену Flash 9 и проверить список отображения перед сверкой пикселей.
package demo
{
    import flash.display.DisplayObject;
    import flash.display.DisplayObjectContainer;
    import flash.display.Graphics;
    import flash.display.MovieClip;
    import flash.display.Shape;
    import flash.display.Sprite;

    public class GraphicsMovie extends MovieClip
    {
        // EN: Build overlapping layers with native geometry.
        // RU: Построить слои с перекрытием и нативной геометрией.
        public function GraphicsMovie()
        {
            graphics.beginFill(0xaa0000);
            graphics.drawRect(2, 2, 18, 18);
            graphics.endFill();

            var clip:MovieClip = new MovieClip();
            clip.name = "overlay";
            clip.x = 6;
            clip.y = 5;
            clip.scaleX = 2;
            clip.scaleY = 1;
            clip.graphics.beginFill(0x0000cc);
            clip.graphics.drawRect(0, 0, 4, 8);
            clip.graphics.endFill();
            addChild(clip);

            var group:Sprite = new Sprite();
            group.x = 24;
            group.y = 2;
            var circle:Shape = new Shape();
            circle.name = "circle";
            var pen:Graphics = circle.graphics;
            pen.beginFill(0x009900);
            var draw:Function = pen.drawCircle;
            draw(8, 8, 6);
            pen.endFill();
            group.addChild(circle);
            var round:Shape = new Shape();
            round.x = 16;
            round.graphics.beginFill(0xcc7700);
            round.graphics.drawRoundRect(0, 0, 16, 14, 12);
            round.graphics.endFill();
            group.addChild(round);
            addChild(group);
            trace("types", this is MovieClip, clip is Sprite, group is DisplayObjectContainer,
                !(group is MovieClip), circle is DisplayObject, !(circle is Sprite),
                pen is Graphics, circle.graphics === pen);
            trace("list", numChildren, group.numChildren, getChildAt(0) === clip,
                getChildAt(1) === group, getChildByName("overlay") === clip,
                group.getChildByName("circle") === circle, group.getChildIndex(round), contains(circle),
                circle.parent === group, clip.scaleX, clip.alpha, Math.round(circle.width));

            var old:Shape = new Shape();
            old.x = 2;
            old.y = 29;
            old.graphics.beginFill(0xff00ff);
            old.graphics.drawRect(0, 0, 10, 10);
            addChild(old);
            trace("remove", removeChildAt(2) === old, old.parent === null, numChildren, !contains(old));

            var hidden:Shape = new Shape();
            hidden.x = 24;
            hidden.y = 28;
            hidden.graphics.beginFill(0xcc00cc);
            hidden.graphics.drawRect(0, 0, 10, 10);
            hidden.visible = false;
            addChild(hidden);

            var wedge:Shape = new Shape();
            wedge.graphics.beginFill(0x00cccc, 0.5);
            wedge.graphics.drawEllipse(41, 28, 12, 10);
            wedge.graphics.endFill();
            wedge.graphics.lineStyle(2, 0x660066, 1, false, "normal", "square", "bevel");
            wedge.graphics.moveTo(6, 43);
            wedge.graphics.curveTo(15, 43, 24, 43);
            wedge.graphics.lineStyle();
            wedge.graphics.moveTo(26, 43);
            wedge.graphics.lineTo(31, 43);
            addChild(wedge);

            var cleared:Shape = new Shape();
            cleared.graphics.beginFill(0xff00ff);
            cleared.graphics.drawRect(55, 24, 8, 8);
            cleared.graphics.clear();
            addChild(cleared);
            trace("styles", !hidden.visible, cleared.width == 0, numChildren);
            try
            {
                getChildAt(12);
            }
            catch (index:RangeError)
            {
                trace("bounds", index.errorID);
            }
            try
            {
                pen.drawRect(999999, 0, 10, 4);
            }
            catch (size:ArgumentError)
            {
                trace("coordinate", size.errorID, Math.round(circle.width));
            }
        }
    }
}
