/* Copyright (c) 2026 bhgv
 * EN: Check Player 9 record values, typed events, native functions and form data.
 * RU: Проверить записи, типизированные события, нативные функции и формы Player 9.
 */
package demo
{
    import flash.accessibility.AccessibilityProperties;
    import flash.display.MovieClip;
    import flash.display.Sprite;
    import flash.events.*;
    import flash.media.ID3Info;
    import flash.media.SoundLoaderContext;
    import flash.media.SoundTransform;
    import flash.net.FileFilter;
    import flash.net.URLRequestHeader;
    import flash.net.URLVariables;
    import flash.printing.PrintJobOptions;
    import flash.printing.PrintJobOrientation;
    import flash.text.*;
    import flash.ui.ContextMenuBuiltInItems;
    import flash.ui.ContextMenuItem;
    import flash.utils.*;

    public class Player9LibraryMovie extends MovieClip
    {
        public function Player9LibraryMovie()
        {
            checkRecords();
            checkRecordUpdates();
            checkEvents();
            checkEventUpdates();
            checkFunctions();
            checkError();
            checkForm();
        }

        private function checkRecords():void
        {
            var a:AccessibilityProperties = new AccessibilityProperties();
            trace("access-default|" + (a.name === null) + "|" + a.silent);
            a.name = "play";
            a.silent = true;
            trace("access|" + a.name + "|" + a.silent + "|" + getQualifiedClassName(a));

            var id3:ID3Info = new ID3Info();
            id3.artist = "artist";
            trace("id3|" + id3.artist + "|" + (id3.album === null));
            var context:SoundLoaderContext = new SoundLoaderContext();
            context.checkPolicyFile = true;
            trace("sound-context|" + context.bufferTime + "|" + context.checkPolicyFile);
            var matrix:SoundTransform = new SoundTransform(0.25, 1);
            trace("pan-right|" + matrix.volume + "|" + matrix.pan + "|" + matrix.leftToLeft);
            matrix.pan = -1;
            trace("pan-left|" + (Math.abs(matrix.pan + 1) < 0.000001) + "|" + matrix.rightToRight);
            matrix.leftToRight = 0.25;
            trace("pan-cross|" + matrix.pan + "|" + matrix.leftToRight);

            var header:URLRequestHeader = new URLRequestHeader("X-Name", "first");
            var wildcard:* = header;
            var key:String = "value";
            wildcard[key] = "second";
            trace("header|" + header.name + "|" + wildcard[key] + "|" + new URLRequestHeader().value.length);
            var filter:FileFilter = new FileFilter("Text", "*.txt");
            trace("filter|" + filter.extension + "|" + (filter.macType === null));
            var options:PrintJobOptions = new PrintJobOptions(true);
            var orient:Class = getDefinitionByName("flash.printing::PrintJobOrientation") as Class;
            trace("printing|" + options.printAsBitmap + "|" + orient["LANDSCAPE"] + "|" + PrintJobOrientation.PORTRAIT);

            var metrics:TextLineMetrics = new TextLineMetrics(1, 2, 3, 4, 5, 6);
            var settings:CSMSettings = new CSMSettings(12, 0.25, 0.75);
            var extent:TextExtent = new TextExtent(1, 2, 3, 4, 5, 6);
            var format:TextFormat = new TextFormat();
            var run:TextRun = new TextRun(2, 5, format);
            trace("metrics|" + metrics.x + "|" + metrics.width + "|" + metrics.ascent + "|" + metrics.leading);
            trace("settings|" + settings.fontSize + "|" + settings.insideCutoff + "|" + settings.outsideCutoff);
            trace("extent|" + extent.width + "|" + extent.textFieldHeight + "|" + extent.descent);
            trace("run|" + run.beginIndex + "|" + run.endIndex + "|" + (run.textFormat === format));
            var menu:ContextMenuBuiltInItems = new ContextMenuBuiltInItems();
            menu.print = false;
            var copied:ContextMenuBuiltInItems = menu.clone();
            copied.zoom = false;
            trace("menu-base|" + (copied !== menu) + "|" + copied.print + "|" + menu.zoom + "|" + copied.zoom);
            var tagClass:Class = getDefinitionByName("flash.xml::XMLTag") as Class;
            var tag:* = new tagClass();
            tag.type = 1;
            tag.value = "item";
            tag.attrs = {name: "value"};
            trace("tag|" + tag.type + "|" + tag.value + "|" + tag.attrs.name);
        }


        /* EN: Assign distinct typed field values and check that all fields survive native reads.
         * RU: Присвоить разные значения типизированным полям и сверить их при нативном чтении. */
        private function checkRecordUpdates():void
        {
            var access:AccessibilityProperties = new AccessibilityProperties();
            access.description = "information";
            access.forceSimple = true;
            access.noAutoLabeling = true;
            access.shortcut = "Ctrl+F";
            trace("access fields", access.description, access.forceSimple, access.noAutoLabeling, access.shortcut);

            var id3:ID3Info = new ID3Info();
            id3.comment = "note";
            id3.genre = "style";
            id3.songName = "song";
            id3.track = "5";
            id3.year = "2007";
            trace("id3 fields", id3.comment, id3.genre, id3.songName, id3.track, id3.year);

            var filter:FileFilter = new FileFilter("Text", "*.txt");
            filter.description = "Picture";
            filter.extension = "*.png";
            filter.macType = "PNGf";
            trace("filter fields", filter.description, filter.extension, filter.macType);

            var extent:TextExtent = new TextExtent(1, 2, 3, 4, 5, 6);
            trace("extent fields", extent.height, extent.ascent, extent.textFieldWidth);

            var matrix:SoundTransform = new SoundTransform();
            matrix.volume = 0.125;
            matrix.leftToLeft = 0.25;
            matrix.rightToRight = 0.5;
            matrix.rightToLeft = 0.75;
            trace("sound fields", matrix.volume, matrix.leftToLeft, matrix.rightToRight, matrix.rightToLeft);

            var item:ContextMenuItem = new ContextMenuItem("entry");
            var copy:ContextMenuItem = item.clone();
            copy.enabled = false;
            copy.separatorBefore = true;
            copy.visible = false;
            trace("item fields", item.enabled, item.separatorBefore, item.visible, copy.enabled,
                copy.separatorBefore, copy.visible);

            var builtIn:ContextMenuBuiltInItems = new ContextMenuBuiltInItems();
            builtIn.forwardAndBack = false;
            builtIn.loop = false;
            builtIn.play = false;
            builtIn.quality = false;
            builtIn.rewind = false;
            builtIn.save = false;
            var builtInCopy:ContextMenuBuiltInItems = builtIn.clone();
            trace("menu flags", builtInCopy.forwardAndBack, builtInCopy.loop, builtInCopy.play,
                builtInCopy.quality, builtInCopy.rewind, builtInCopy.save, builtInCopy.zoom);
        }

        private function checkEvents():void
        {
            var error:ArgumentError = new ArgumentError("problem", 14);
            var asyncEvent:AsyncErrorEvent = new AsyncErrorEvent(AsyncErrorEvent.ASYNC_ERROR, false, false, "details", error);
            var next:AsyncErrorEvent = asyncEvent.clone() as AsyncErrorEvent;
            trace("async|" + (next is ErrorEvent) + "|" + (next.error === error) + "|" + next.text);
            var ime:IMEEvent = new IMEEvent(IMEEvent.IME_COMPOSITION, false, true, "composition");
            trace("ime|" + (ime is TextEvent) + "|" + TextEvent(ime.clone()).text);
            var menuTarget:Sprite = new Sprite();
            var menuEvent:ContextMenuEvent = new ContextMenuEvent(ContextMenuEvent.MENU_ITEM_SELECT, false, false, menuTarget, this);
            var item:ContextMenuItem = new ContextMenuItem("run", true, false);
            var clone:ContextMenuItem = item.clone();
            var dispatcher:IEventDispatcher = item;
            var owner:* = parent;
            var called:Boolean = false;
            dispatcher.addEventListener(ContextMenuEvent.MENU_ITEM_SELECT, function(event:ContextMenuEvent):void
            {
                called = event.mouseTarget === menuTarget && event.contextMenuOwner === owner;
            });
            menuEvent.contextMenuOwner = parent;
            var dispatch:Function = dispatcher.dispatchEvent;
            dispatch(menuEvent);
            var menuCopy:ContextMenuEvent = menuEvent.clone() as ContextMenuEvent;
            trace("menu-event|" + (menuCopy.mouseTarget === menuTarget) + "|" + (menuCopy.contextMenuOwner === parent) + "|" + called);
            trace("menu-item|" + clone.caption + "|" + clone.separatorBefore + "|" + clone.enabled + "|" +
                clone.visible + "|" + (clone is IEventDispatcher) + "|" + clone.hasEventListener(ContextMenuEvent.MENU_ITEM_SELECT));

            var data:ByteArray = new ByteArray();
            data.writeByte(22);
            var net:NetFilterEvent = new NetFilterEvent("filter", false, false, null, data);
            var copied:NetFilterEvent = net.clone() as NetFilterEvent;
            trace("net-filter|" + (copied.header === null) + "|" + (copied.data === data) + "|" +
                (copied.toString().indexOf("[NetTransformEvent") === 0));
            var info:Object = {code: "Net.Test"};
            var status:NetStatusEvent = new NetStatusEvent(NetStatusEvent.NET_STATUS, false, false, info);
            var updates:Array = [{name: "x", code: "change"}];
            var sync:SyncEvent = new SyncEvent(SyncEvent.SYNC, false, false, updates);
            trace("net-status|" + (NetStatusEvent(status.clone()).info === info) + "|" + status.info.code);
            trace("sync|" + (SyncEvent(sync.clone()).changeList === updates) + "|" + sync.changeList[0].name);
        }


        /* EN: Check that native clones preserve subclass, flags and a counted text payload.
         * RU: Сверить подкласс, флаги и текст известной длины в нативных копиях событий. */
        private function checkEventUpdates():void
        {
            var events:Array = [
                new TextEvent("text", true, true, "payload"),
                new ErrorEvent("error", true, true, "payload"),
                new IOErrorEvent("ioError", true, true, "payload"),
                new SecurityErrorEvent("securityError", true, true, "payload")
            ];
            for each (var original:TextEvent in events)
            {
                var name:String = getQualifiedClassName(original);
                var clone:TextEvent = original.clone() as TextEvent;
                var shortName:String = name.substring(name.lastIndexOf("::") + 2);
                trace("text event", name, clone !== original && getQualifiedClassName(clone) === name &&
                    clone.type === original.type && clone.text === "payload" && clone.bubbles && clone.cancelable,
                    clone.toString().indexOf("[" + shortName + " type=\"" + original.type + "\"") === 0 &&
                    clone.toString().indexOf("text=\"payload\"") >= 0);
            }

            var target:Sprite = new Sprite();
            var menu:ContextMenuEvent = new ContextMenuEvent("menuSelect");
            menu.mouseTarget = target;
            var status:NetStatusEvent = new NetStatusEvent("netStatus");
            var sync:SyncEvent = new SyncEvent("sync");
            status.info = {code: "Net.Fixture"};
            sync.changeList = [{name: "term", code: "change"}];
            trace("event updates", ContextMenuEvent(menu.clone()).mouseTarget === target,
                NetStatusEvent(status.clone()).info.code, SyncEvent(sync.clone()).changeList[0].name);
            trace("event labels", label(menu, "ContextMenuEvent"), label(status, "NetStatusEvent"),
                label(sync, "SyncEvent"), label(new DataEvent("data"), "DataEvent"),
                label(new IMEEvent("imeComposition"), "IMEEvent"),
                label(new AsyncErrorEvent("asyncError"), "AsyncErrorEvent"));
        }


        /* EN: Compare the formatted class and event type using the native event's runtime type.
         * RU: Сверить класс и тип в строковом представлении нативного события. */
        private function label(event:Event, className:String):Boolean
        {
            return event.toString().indexOf("[" + className + " type=\"" + event.type + "\"") === 0;
        }

        private function checkFunctions():void
        {
            trace("uri|" + encodeURI("a:/b?x=☃") + "|" + encodeURIComponent("a:/b?x=☃"));
            trace("decode|" + decodeURI("%2f%E2%98%83") + "|" + decodeURIComponent("%2f%00%E2%98%83").length);
            var malformed:Boolean = false;
            try
            {
                decodeURIComponent("%E2%28%A1");
            }
            catch (e:URIError)
            {
                malformed = e.errorID === 1052;
            }
            var invalidScalar:Boolean = false;
            try
            {
                encodeURIComponent(String.fromCharCode(0xd800));
            }
            catch (e:URIError)
            {
                invalidScalar = e.errorID === 1052;
            }
            trace("uri-error|" + malformed + "|" + invalidScalar);
            trace("escape|" + escape("é😀+") + "|" + unescape("%E9%uD83D%uDE00+").length + "|" + unescape("%qq"));
            trace("multibyte|" + escapeMultiByte("é +") + "|" + unescapeMultiByte("%C3%A9%20%2B"));
            trace("xml-name|" + isXMLName("éclair") + "|" + isXMLName("_a2-b.c") + "|" +
                isXMLName("a:b") + "|" + isXMLName(null));
            trace("xml-qname|" + isXMLName(new QName("urn:library", "chapter")) + "|" +
                isXMLName(new QName(null, "chapter")) + "|" +
                isXMLName(new QName("urn:library", "*")) + "|" + isXMLName(new QName("urn:library", "x:y")));

            var parse:Function = getDefinitionByName("parseInt") as Function;
            var encode:Function = getDefinitionByName("flash.utils::escapeMultiByte") as Function;
            var clock:Function = getDefinitionByName("flash.utils.getTimer") as Function;
            var reflected:Function = getDefinitionByName("flash.utils::getQualifiedClassName") as Function;
            var log:Function = getDefinitionByName("trace") as Function;
            log("global-functions|" + parse("17", 8) + "|" + encode("space here") + "|" + (clock() >= 0) +
                "|" + reflected(new URLRequestHeader()) + "|" + (parse === getDefinitionByName("parseInt")));
            trace("globals|" + (getDefinitionByName("Infinity") === Infinity) + "|" +
                isNaN(Number(getDefinitionByName("NaN"))) + "|" + (getDefinitionByName("undefined") === undefined));
        }

        // EN: Check error identity, counted message and extraction of the release-mode method.
        // RU: Проверить тип ошибки, сообщение с длиной и получение метода режима выпуска.
        private function checkError():void
        {
            try
            {
                getDefinitionByName("missing.package::Fault");
            }
            catch (e:ReferenceError)
            {
                trace("missing|" + e.errorID + "|" + e.toString());
                var read:Function = e.getStackTrace;
                trace("stack|" + (e.getStackTrace() === null) + "|" + (read() === null) + "|" + read.length);
            }
        }

        private function checkForm():void
        {
            var form:URLVariables = new URLVariables("x=A%20B&x=C+D&unicode=%D0%AF&empty=&v=one=two");
            var repeated:Array = form.x;
            trace("form|" + repeated.length + "|" + repeated[0] + "|" + repeated[1] + "|" +
                form.unicode + "|" + form.empty.length + "|" + form.v);
            form.decode("x=third&key%20name=two+spaces+here");
            form.extra = ["one", "two"];
            var encoded:String = String(form);
            var cycle:URLVariables = new URLVariables(encoded);
            trace("form-copy|" + cycle.x[2] + "|" + cycle["key name"] + "|" + cycle.extra[1] + "|" +
                cycle.unicode + "|" + (form.x === repeated) + "|" + (encoded === form.toString()));
            var invalid:Boolean = false;
            try
            {
                form.decode("invalid");
            }
            catch (e:Error)
            {
                invalid = e.errorID === 2101;
            }
            trace("form-error|" + invalid);
        }
    }
}
