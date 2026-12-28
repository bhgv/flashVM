/* Copyright (c) 2026 bhgv
 * EN: Observe a local play flag and build a cubic path from live vectors.
 * RU: Наблюдать локальный флаг и строить кубический контур из живых векторов.
 */
package
{
    import flash.display.MovieClip;
    import flash.display.Sprite;
    import flash.system.ApplicationDomain;

    public final class TimelinePathMovie extends Sprite
    {


        // EN: Compare explicit commands, not elapsed time or global host state.
        // RU: Сверять явные команды, а не время или состояние всего хоста.
        public function TimelinePathMovie()
        {
            var parentClip:MovieClip = new MovieClip();
            var clip:MovieClip = new MovieClip();
            parentClip.addChild(clip);
            this.addChild(parentClip);
            var visible:Boolean = "isPlaying" in clip;
            if (clip.hasOwnProperty("isPlaying") != visible ||
                clip.propertyIsEnumerable("isPlaying") || ("isPlaying" in new Sprite()))
            {
                trace("play reflection error");
                return;
            }
            var oldPathClass:Class = null;
            var oldCommands:Class = null;
            var oldPath:Object = null;
            if (!visible)
            {
                // EN: The older vector class may exist, but its new member must not.
                // RU: Старый класс векторов может существовать, но без нового метода.
                try
                {
                    oldPathClass = this.definition("flash.display.GraphicsPath") as Class;
                }
                catch (missing:ReferenceError)
                {
                }
                if (oldPathClass != null)
                {
                    oldPath = new oldPathClass();
                    oldCommands = this.definition("flash.display.GraphicsPathCommand") as Class;
                    if ("cubicCurveTo" in oldPath || oldPath.hasOwnProperty("cubicCurveTo") ||
                        "CUBIC_CURVE_TO" in oldCommands || oldCommands.hasOwnProperty("CUBIC_CURVE_TO"))
                    {
                        trace("old path reflection error");
                        return;
                    }
                }
                trace("hidden");
                return;
            }
            clip.stop();
            trace(clip["isPlaying"]);
            clip.play();
            parentClip.stop();
            trace(clip["isPlaying"] + " " + parentClip["isPlaying"]);
            clip.gotoAndStop(1);
            trace(clip["isPlaying"]);
            clip.gotoAndPlay(1);
            trace(clip["isPlaying"]);
            var dynamicClip:Object = clip;
            try
            {
                dynamicClip["isPlaying"] = false;
            }
            catch (readonly:ReferenceError)
            {
                trace("readonly");
            }
            trace(clip["isPlaying"]);
            this.testPath();
        }


        // EN: Resolve an exact name in the movie's application domain.
        // RU: Разрешить точное имя в домене приложения ролика.
        private function definition(name:String):Object
        {
            var domain:ApplicationDomain = ApplicationDomain.currentDomain;
            return domain.getDefinition(name);
        }


        // EN: Append in-place, reject invalid commands atomically, then draw.
        // RU: Дописать на месте, атомарно отклонить неверные команды и нарисовать.
        private function testPath():void
        {
            var pathClass:Class = this.definition("flash.display.GraphicsPath") as Class;
            var commandClass:Class = this.definition("flash.display.GraphicsPathCommand") as Class;
            var path:Object = new pathClass();
            if (!("cubicCurveTo" in path) || !path.hasOwnProperty("cubicCurveTo") ||
                path.propertyIsEnumerable("cubicCurveTo") ||
                !("CUBIC_CURVE_TO" in commandClass) ||
                !commandClass.hasOwnProperty("CUBIC_CURVE_TO") ||
                commandClass.propertyIsEnumerable("CUBIC_CURVE_TO"))
            {
                trace("path reflection error");
                return;
            }
            path.moveTo(10, 10);
            var commands:Object = path.commands;
            var data:Object = path.data;
            var cubic:Function = path["cubicCurveTo"];
            try
            {
                cubic(10, 90, 90, 90, 90);
            }
            catch (arity:ArgumentError)
            {
                trace("arity");
            }
            try
            {
                cubic(10, Number.NaN, 90, 90, 90, 10);
            }
            catch (bad:ArgumentError)
            {
                trace("coordinate");
            }
            trace(commands.length + " " + data.length);
            cubic(10, 90, 90, 90, 90, 10);
            path.lineTo(10, 10);
            trace(commandClass["CUBIC_CURVE_TO"] + " " + commands[1] + " " +
                commands.length + " " + data.length);
            trace((commands === path.commands) + " " + (data === path.data));
            var canvas:Sprite = new Sprite();
            this.addChild(canvas);
            canvas.graphics.beginFill(0x5080C0);
            canvas.graphics.drawPath(path.commands, path.data);
            canvas.graphics.endFill();
            trace(canvas.hitTestPoint(50, 40, true) + " " + canvas.hitTestPoint(50, 90, true));
        }
    }
}
