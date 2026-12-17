/* Copyright (c) 2026 bhgv
 * EN: Check Player 9 display constants through static, reflected and native paths.
 * RU: Проверить константы сцены Player 9 напрямую, через рефлексию и нативные операции.
 */
package demo
{
    import flash.display.*;
    import flash.geom.Point;
    import flash.net.ObjectEncoding;
    import flash.net.SharedObjectFlushStatus;
    import flash.net.URLLoaderDataFormat;
    import flash.net.URLRequestMethod;
    import flash.utils.getDefinitionByName;
    import flash.utils.getQualifiedClassName;
    import flash.utils.getQualifiedSuperclassName;

    public class DisplayOptionsMovie extends MovieClip
    {
        /* EN: Exercise each class and representative runtime consumers.
         * RU: Проверить каждый класс и реальные операции с константами. */
        public function DisplayOptionsMovie()
        {
            check(ActionScriptVersion, "ActionScriptVersion",
                ["ACTIONSCRIPT2", "ACTIONSCRIPT3"],
                [ActionScriptVersion.ACTIONSCRIPT2, ActionScriptVersion.ACTIONSCRIPT3]);
            check(BitmapDataChannel, "BitmapDataChannel",
                ["RED", "GREEN", "BLUE", "ALPHA"],
                [BitmapDataChannel.RED, BitmapDataChannel.GREEN, BitmapDataChannel.BLUE, BitmapDataChannel.ALPHA]);
            check(BlendMode, "BlendMode",
                ["NORMAL", "LAYER", "MULTIPLY", "SCREEN", "LIGHTEN", "DARKEN", "DIFFERENCE", "ADD", "SUBTRACT", "INVERT", "ALPHA", "ERASE", "OVERLAY", "HARDLIGHT"],
                [BlendMode.NORMAL, BlendMode.LAYER, BlendMode.MULTIPLY, BlendMode.SCREEN, BlendMode.LIGHTEN, BlendMode.DARKEN, BlendMode.DIFFERENCE, BlendMode.ADD, BlendMode.SUBTRACT, BlendMode.INVERT, BlendMode.ALPHA, BlendMode.ERASE, BlendMode.OVERLAY, BlendMode.HARDLIGHT]);
            check(CapsStyle, "CapsStyle",
                ["NONE", "ROUND", "SQUARE"],
                [CapsStyle.NONE, CapsStyle.ROUND, CapsStyle.SQUARE]);
            check(JointStyle, "JointStyle",
                ["BEVEL", "MITER", "ROUND"],
                [JointStyle.BEVEL, JointStyle.MITER, JointStyle.ROUND]);
            check(LineScaleMode, "LineScaleMode",
                ["HORIZONTAL", "NONE", "NORMAL", "VERTICAL"],
                [LineScaleMode.HORIZONTAL, LineScaleMode.NONE, LineScaleMode.NORMAL, LineScaleMode.VERTICAL]);
            check(StageAlign, "StageAlign",
                ["BOTTOM", "BOTTOM_LEFT", "BOTTOM_RIGHT", "LEFT", "RIGHT", "TOP", "TOP_LEFT", "TOP_RIGHT"],
                [StageAlign.BOTTOM, StageAlign.BOTTOM_LEFT, StageAlign.BOTTOM_RIGHT, StageAlign.LEFT, StageAlign.RIGHT, StageAlign.TOP, StageAlign.TOP_LEFT, StageAlign.TOP_RIGHT]);
            check(StageDisplayState, "StageDisplayState",
                ["NORMAL", "FULL_SCREEN"],
                [StageDisplayState.NORMAL, StageDisplayState.FULL_SCREEN]);
            check(StageQuality, "StageQuality",
                ["LOW", "MEDIUM", "HIGH", "BEST"],
                [StageQuality.LOW, StageQuality.MEDIUM, StageQuality.HIGH, StageQuality.BEST]);
            check(StageScaleMode, "StageScaleMode",
                ["EXACT_FIT", "NO_BORDER", "NO_SCALE", "SHOW_ALL"],
                [StageScaleMode.EXACT_FIT, StageScaleMode.NO_BORDER, StageScaleMode.NO_SCALE, StageScaleMode.SHOW_ALL]);
            checkConstruction();
            stage.align = StageAlign.TOP_LEFT;
            stage.scaleMode = StageScaleMode.NO_SCALE;
            trace("stage|" + stage.align + "|" + stage.scaleMode);

            var shape:Shape = new Shape();
            shape.graphics.lineStyle(2, 0x112233, 1, false, LineScaleMode.NORMAL, CapsStyle.SQUARE, JointStyle.BEVEL);
            shape.graphics.moveTo(2, 2);
            shape.graphics.lineTo(12, 12);
            addChild(shape);
            shape.blendMode = BlendMode.MULTIPLY;
            var invalid:Boolean = false;
            try
            {
                shape.blendMode = "unknown";
            }
            catch (error:ArgumentError)
            {
                invalid = error.errorID == 2008;
            }
            trace("blend|" + shape.blendMode + "|" + invalid);

            var source:BitmapData = new BitmapData(1, 1, true, 0xff803322);
            var target:BitmapData = new BitmapData(1, 1, true, 0xff000000);
            target.copyChannel(source, source.rect, new Point(), BitmapDataChannel.RED, BitmapDataChannel.BLUE);
            trace("channel|" + (target.getPixel(0, 0) === uint(0x000080)));

            var reflected:* = getDefinitionByName("flash.display::BlendMode");
            var key:String = "MULTIPLY";
            var readOnly:Boolean = false;
            try
            {
                reflected[key] = "screen";
            }
            catch (error:ReferenceError)
            {
                readOnly = error.errorID == 1074;
            }
            trace("const|" + readOnly + "|" + reflected[key]);
        }


        /* EN: Exercise the zero-argument SDK constructors through the class tokens.
         * RU: Проверить конструкторы SDK без аргументов через маркеры классов. */
        private function checkConstruction():void
        {
            var classes:Array = [ActionScriptVersion, BitmapDataChannel, BlendMode, CapsStyle,
                GradientType, InterpolationMethod, JointStyle, LineScaleMode, PixelSnapping,
                SWFVersion, SpreadMethod, StageAlign, StageDisplayState, StageQuality, StageScaleMode,
                ObjectEncoding, SharedObjectFlushStatus, URLLoaderDataFormat, URLRequestMethod];
            for each (var kind:Class in classes)
            {
                var value:Object = new kind();
                var wrongArity:uint = 0;
                try
                {
                    new kind(1);
                }
                catch (error:ArgumentError)
                {
                    wrongArity = error.errorID;
                }
                trace("option instance|" + getQualifiedClassName(value) + "|" + getQualifiedSuperclassName(value) +
                      "|" + (value instanceof kind) + "|" + (value.constructor === kind) +
                      "|" + kind.prototype.isPrototypeOf(value) + "|" + wrongArity);
            }

            var mode:BlendMode = new BlendMode();
            var other:StageAlign = new StageAlign();
            var wrongType:uint = 0;
            try
            {
                BlendMode(other);
            }
            catch (castError:TypeError)
            {
                wrongType = castError.errorID;
            }
            trace("option types|" + (mode is BlendMode) + "|" + ((other as BlendMode) === null) +
                  "|" + (BlendMode(mode) === mode) + "|" + wrongType);
        }


        /* EN: Verify one class's identity, base and counted member names against the Player 9 SWC.
         * RU: Сверить идентичность класса, его базу и имена членов со SWC Player 9. */
        private function check(type:Class, name:String, members:Array, expected:Array):void
        {
            var qualified:String = "flash.display::" + name;
            var resolved:Class = getDefinitionByName(qualified) as Class;
            var ok:Boolean = resolved === type && getQualifiedClassName(resolved) === qualified &&
                getQualifiedSuperclassName(resolved) === "Object";
            for (var i:int = 0; i < members.length; ++i)
            {
                var member:String = members[i];
                ok = ok && member in resolved && resolved[member] === expected[i];
            }
            trace(name + "|" + ok);
        }
    }
}
