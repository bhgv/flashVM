/* Copyright (c) 2026 bhgv
 * EN: Verify typed display metadata, timeline records and LoaderInfo delivery.
 * RU: Сверить типизированные метаданные сцены, записи таймлайна и события LoaderInfo.
 */
package demo
{
    import flash.accessibility.AccessibilityImplementation;
    import flash.accessibility.AccessibilityProperties;
    import flash.display.AVM1Movie;
    import flash.display.Bitmap;
    import flash.display.BitmapData;
    import flash.display.DisplayObject;
    import flash.display.DisplayObjectContainer;
    import flash.display.FrameLabel;
    import flash.display.Graphics;
    import flash.display.InteractiveObject;
    import flash.display.Loader;
    import flash.display.LoaderInfo;
    import flash.display.MorphShape;
    import flash.display.MovieClip;
    import flash.display.Scene;
    import flash.display.Sprite;
    import flash.display.Stage;
    import flash.events.Event;
    import flash.events.EventDispatcher;
    import flash.geom.Point;
    import flash.geom.Rectangle;
    import flash.utils.getQualifiedClassName;

    public final class Player9DisplayContractMovie extends MovieClip
    {
        private var messages:int;
        private var plate:Sprite;
        private var texture:BitmapData;


        /* EN: Exercise each contract on actual display and event objects.
         * RU: Проверить контракты на объектах сцены и событий. */
        public function Player9DisplayContractMovie()
        {
            metadata();
            loading();
            hits();
            pixelOperations();
            var labels:Array = [new FrameLabel("opening", 2)];
            var scene:Scene = new Scene("chapter", labels, 5);
            trace("scene", scene.name, scene.numFrames, scene.labels === labels, scene.labels[0].frame);
            for each (var kind:Class in [DisplayObject, DisplayObjectContainer, InteractiveObject,
                                        Graphics, LoaderInfo, Stage, AVM1Movie, MorphShape])
            {
                var errorID:int = 0;
                try
                {
                    new kind();
                }
                catch (error:ArgumentError)
                {
                    errorID = error.errorID;
                }
                trace("abstract", getQualifiedClassName(kind), errorID);
            }
        }


        /* EN: Attach, read and clear the two accessibility objects on their declaring bases.
         * RU: Присоединить, прочитать и сбросить два объекта доступности через их базовые классы. */
        private function metadata():void
        {
            var item:InteractiveObject = new Sprite();
            var display:DisplayObject = item;
            display.y = 15;
            addChild(item);
            var props:AccessibilityProperties = new AccessibilityProperties();
            props.name = "item";
            var impl:AccessibilityImplementation = new AccessibilityImplementation();
            impl.stub = true;
            trace("default", display.accessibilityProperties === null, item.accessibilityImplementation === null,
                stage.stageFocusRect, display.mouseY);
            display.accessibilityProperties = props;
            item.accessibilityImplementation = impl;
            stage.stageFocusRect = false;
            trace("metadata", display.accessibilityProperties === props, display.accessibilityProperties.name,
                item.accessibilityImplementation === impl, item.accessibilityImplementation.stub, stage.stageFocusRect);
            display.accessibilityProperties = null;
            item.accessibilityImplementation = null;
            stage.stageFocusRect = true;
            trace("reset", display.accessibilityProperties === null, item.accessibilityImplementation === null,
                stage.stageFocusRect);
        }


        /* EN: Deliver an application event through a LoaderInfo channel and guard its own event table.
         * RU: Доставить событие через канал LoaderInfo и проверить защиту его собственной таблицы. */
        private function loading():void
        {
            var info:LoaderInfo = new Loader().contentLoaderInfo;
            var channel:EventDispatcher = info.sharedEvents;
            var other:EventDispatcher = new Loader().contentLoaderInfo.sharedEvents;
            channel.addEventListener("fixture", function(event:Event):void {
                if (event.target === channel && event.currentTarget === channel)
                {
                    ++messages;
                }
            });
            info.addEventListener("fixture", function(event:Event):void { messages += 100; });
            var denied:int;
            try
            {
                info.dispatchEvent(new Event("fixture"));
            }
            catch (error:Error)
            {
                denied = error.errorID;
            }
            channel.dispatchEvent(new Event("fixture"));
            other.dispatchEvent(new Event("fixture"));
            trace("loader events", channel === info.sharedEvents, channel !== other, denied, messages);
            var vars:Object = loaderInfo.parameters;
            trace("root params", vars !== null, vars.hasOwnProperty("absent"));
            var lookup:Function = LoaderInfo.getLoaderInfoByDefinition;
            trace("definitions", LoaderInfo.getLoaderInfoByDefinition(Player9DisplayContractMovie) === loaderInfo,
                lookup(this) === loaderInfo, lookup(Sprite) === null);
            trace("domains", loaderInfo.sameDomain, loaderInfo.childAllowsParent, loaderInfo.parentAllowsChild);
            try
            {
                trace(info.sameDomain);
            }
            catch (error:Error)
            {
                trace("pending relation", error.errorID);
            }
        }


        /* EN: Query painted, overlapping children after translating the container.
         * RU: Найти закрашенных перекрывающихся потомков после сдвига контейнера. */
        private function hits():void
        {
            plate = new Sprite();
            plate.name = "plate";
            plate.x = 50;
            plate.y = 25;
            addChild(plate);
            var back:Sprite = new Sprite();
            back.graphics.beginFill(0x003366);
            back.graphics.drawRect(0, 0, 12, 12);
            plate.addChild(back);
            var front:Sprite = new Sprite();
            front.name = "front";
            front.x = 4;
            front.graphics.beginFill(0x330066);
            front.graphics.drawRect(0, 0, 12, 12);
            front.mouseEnabled = false;
            plate.addChild(front);
            stage.focus = front;
            trace("focus", stage.focus === front, stage.isFocusInaccessible());
            var overlap:Point = new Point(57, 30);
            var found:Array = plate.getObjectsUnderPoint(overlap);
            trace("hits", found.length, found[0] === back, found[1] === front,
                plate.getObjectsUnderPoint(new Point(7, 5)).length,
                plate.areInaccessibleObjectsUnderPoint(overlap));
            if (loaderInfo.parameters.origin === "foreign")
            {
                addEventListener(Event.ENTER_FRAME, afterOrigin);
            }
        }


        /* EN: Modify the hidden image and compare Perlin output with the established native oracle.
         * RU: Изменить скрытый растр и сверить результат Perlin с установленным эталоном. */
        private function pixelOperations():void
        {
            texture = new BitmapData(4, 3, true, 0xff2864b4);
            addChild(new Bitmap(texture));
            texture.lock();
            texture.setPixel32(0, 0, 0);
            trace("locked pixels", texture.getPixel32(0, 0));
            if (loaderInfo.parameters.origin !== "foreign")
            {
                texture.unlock(new Rectangle(0, 0, 1, 1));
            }
            var generated:BitmapData = new BitmapData(4, 3, true, 0);
            var shifted:BitmapData = new BitmapData(4, 3, true, 0);
            generated.perlinNoise(3, 5, 3, 1, false, false);
            shifted.perlinNoise(3, 5, 3, 1, false, false, 7, false,
                [new Point(1, 0), new Point(1, 0), new Point(1, 0)]);
            trace("perlin", generated.getPixel32(1, 0).toString(16), generated.getPixel32(2, 1).toString(16),
                shifted.getPixel32(0, 0) === generated.getPixel32(1, 0));
        }


        /* EN: Report the search after the host assigns a foreign origin to the front child.
         * RU: Вывести результат после назначения хостом другого домена переднему объекту. */
        private function afterOrigin(event:Event):void
        {
            var overlap:Point = new Point(57, 30);
            if (!plate.areInaccessibleObjectsUnderPoint(overlap))
            {
                return;
            }
            removeEventListener(Event.ENTER_FRAME, afterOrigin);
            trace("origin hits", plate.getObjectsUnderPoint(overlap).length,
                plate.areInaccessibleObjectsUnderPoint(overlap));
            trace("origin focus", stage.focus === null, stage.isFocusInaccessible());
            texture.unlock();
        }
    }
}
